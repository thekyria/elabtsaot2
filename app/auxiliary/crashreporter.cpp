
#include "crashreporter.h"

#ifdef ELABTSAOT2_SENTRY
#include "versioninfo.h"

#include <sentry.h>

#include <QByteArray>
#include <QDebug>
#include <QDir>
#include <QProcessEnvironment>
#include <QStandardPaths>
#endif

#include <QLatin1String>
#include <QSettings>
#include <QString>
#include <QVariant>

#include <algorithm>
#include <array>
#ifdef ELABTSAOT2_SENTRY
#include <string>
#endif

using namespace elabtsaot;

namespace {

// Environment variables that Windows and its dialogs, and the C and C++
// libraries use
constexpr std::array KEPT_VARIABLES = {
  "ALLUSERSPROFILE", "APPDATA", "COMSPEC", "HOMEDRIVE", "HOMEPATH", "LANG",
  "LOCALAPPDATA", "NUMBER_OF_PROCESSORS", "OS", "PATH", "PATHEXT",
  "PROCESSOR_ARCHITECTURE", "PROGRAMDATA", "PROGRAMFILES", "PUBLIC",
  "SYSTEMDRIVE", "SYSTEMROOT", "TEMP", "TMP", "USERPROFILE", "WINDIR"
};

// The same for groups of variables: this application's, Qt's, the locale and
// the threads of LAPACK
constexpr std::array KEPT_PREFIXES = {
  "ELABTSAOT2_", "QT_", "QSG_", "LC_", "OMP_", "OPENBLAS_"
};

QString settingsKey(){ return QStringLiteral("crashReports/enabled"); }

} // namespace

bool crashreporter::userAnswered(QSettings const& settings){
  return settings.contains(settingsKey());
}

bool crashreporter::userAgreed(QSettings const& settings){
  return settings.value(settingsKey(), false).toBool();
}

void crashreporter::storeAnswer(QSettings& settings, bool agreed){
  settings.setValue(settingsKey(), agreed);
}

bool crashreporter::keepsVariable(QString const& name){
  auto const isName = [&name](char const* kept){
    return name.compare(QLatin1String(kept), Qt::CaseInsensitive) == 0;
  };
  auto const isPrefix = [&name](char const* kept){
    return name.startsWith(QLatin1String(kept), Qt::CaseInsensitive);
  };
  return std::any_of(KEPT_VARIABLES.begin(), KEPT_VARIABLES.end(), isName)
      || std::any_of(KEPT_PREFIXES.begin(), KEPT_PREFIXES.end(), isPrefix);
}

#ifdef ELABTSAOT2_SENTRY

namespace {

constinit bool started = false; // the SDK runs
constinit bool sending = false; // and the user agrees to it

// volatile, so that the compiler cannot see the crash coming and remove it
constinit int* volatile nowhere = nullptr;

void removeOtherVariables(){
  auto const names = QProcessEnvironment::systemEnvironment().keys();
  for (QString const& name : names)
    if (!crashreporter::keepsVariable(name))
      qunsetenv(name.toLocal8Bit().constData());
}

QString reportsFolder(){
  return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
      + QStringLiteral("/crashes");
}

// Starts the SDK; it sends nothing until it is told that the user agrees
bool startSdk(){

  QString const folder = reportsFolder();
  if (!QDir().mkpath(folder)) {
    qWarning() << "Crash reports are off: cannot create" << folder;
    return false;
  }

  sentry_options_t* options = sentry_options_new();
  // Without a project key (DSN) nothing is sent, and the reports stay in the
  // folder. The SDK deletes those older than 2 days, and the oldest beyond 8 MB.
  if (std::string const dsn = ELABTSAOT2_SENTRY_DSN; !dsn.empty())
    sentry_options_set_dsn(options, dsn.c_str());
  sentry_options_set_database_pathw(options,
      QDir::toNativeSeparators(folder).toStdWString().c_str());
  sentry_options_set_release(options,
      (std::string("elab-tsaot2@") + versioninfo::application()).c_str());
  // Only crashes: no record of when the application is used
  sentry_options_set_auto_session_tracking(options, 0);
  // sentry_close() does not stop the reporting of crashes, but taking back the
  // consent does stop the sending
  sentry_options_set_require_user_consent(options, 1);
  if (sentry_init(options) != 0) {
    qWarning() << "Crash reports are off: the Sentry SDK did not start";
    return false;
  }

  // After the start, as the SDK and its crash handler read the proxy settings
  // from the environment
  removeOtherVariables();

  sentry_set_tag("qt", qVersion());
  std::string const cyusb = versioninfo::cyusb();
  sentry_set_tag("cyusb", cyusb.empty() ? "none" : cyusb.c_str());
  return true;
}

} // namespace

// not-constexpr: tells builds with and without the SDK apart
bool crashreporter::available(){ return !std::string(ELABTSAOT2_SENTRY_DSN).empty(); }

bool crashreporter::reporting(){ return sending; }

bool crashreporter::start(){
  if (!userAgreed(QSettings())) {
    QDir(reportsFolder()).removeRecursively();
    return false;
  }
  if (!started) started = startSdk();
  if (started) sentry_user_consent_give();
  sending = started;
  return sending;
}

void crashreporter::answer(bool agreed){
  QSettings settings;
  storeAnswer(settings, agreed);
  settings.sync(); // so that start() reads it
  if (agreed) {
    start();
    return;
  }
  sending = false;
  if (started) {
    sentry_user_consent_revoke();
    // The crash handler still uses the folder, so only empty it
    for (char const* reports : {"reports", "attachments"}) {
      QString const folder = reportsFolder() + '/' + QLatin1String(reports);
      QDir(folder).removeRecursively();
      QDir().mkpath(folder);
    }
  } else {
    start(); // deletes the whole folder
  }
}

void crashreporter::stop(){
  if (started) sentry_close();
  started = false;
  sending = false;
}

void crashreporter::testCrash(){
  if (sending) *nowhere = 42;
}

#else // no Sentry SDK in this build

// not-constexpr: tells builds with and without the SDK apart
bool crashreporter::available(){ return false; }
// not-constexpr: the same
bool crashreporter::reporting(){ return false; }
// not-constexpr: the same
bool crashreporter::start(){ return false; }
void crashreporter::answer(bool agreed){
  QSettings settings;
  storeAnswer(settings, agreed);
}
// not-constexpr: only empty in a build without the SDK
void crashreporter::stop(){}
// not-constexpr: the same
void crashreporter::testCrash(){}

#endif
