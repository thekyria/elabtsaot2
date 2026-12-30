
#include "crashreporter.h"

#ifdef ELABTSAOT2_SENTRY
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
#include <string>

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

} // namespace

bool crashreporter::userAgreed(QSettings const& settings){
  return settings.value(QStringLiteral("crashReports/enabled"), false).toBool();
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

constinit bool running = false;

// volatile, so that the compiler cannot see the crash coming and remove it
constinit int* volatile nowhere = nullptr;

void removeOtherVariables(){
  auto const names = QProcessEnvironment::systemEnvironment().keys();
  for (QString const& name : names)
    if (!crashreporter::keepsVariable(name))
      qunsetenv(name.toLocal8Bit().constData());
}

} // namespace

bool crashreporter::start(std::string const& version, std::string const& cyusbVersion){

  if (running || !userAgreed(QSettings())) return running;

  QString const folder =
      QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
      + QStringLiteral("/crashes");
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
  sentry_options_set_release(options, ("elab-tsaot2@" + version).c_str());
  // Only crashes: no record of when the application is used
  sentry_options_set_auto_session_tracking(options, 0);
  running = sentry_init(options) == 0;
  if (!running) {
    qWarning() << "Crash reports are off: the Sentry SDK did not start";
    return false;
  }

  // After the start, as the SDK and its crash handler read the proxy settings
  // from the environment
  removeOtherVariables();

  sentry_set_tag("qt", qVersion());
  sentry_set_tag("cyusb", cyusbVersion.empty() ? "none" : cyusbVersion.c_str());
  return true;
}

void crashreporter::stop(){
  if (running) sentry_close();
  running = false;
}

void crashreporter::testCrash(){
  if (running) *nowhere = 42;
}

#else // no Sentry SDK in this build

bool crashreporter::start(std::string const& /*version*/, std::string const& /*cyusbVersion*/){
  return false;
}
// not-constexpr: only empty in a build without the SDK
void crashreporter::stop(){}
// not-constexpr: the same
void crashreporter::testCrash(){}

#endif
