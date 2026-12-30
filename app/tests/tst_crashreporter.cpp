// Switching crash reports on and off, in a build with the Sentry SDK. Uses
// settings and a folder of its own, not the application's. That a crash is
// recorded is checked by CI, which crashes the application.

#include "crashreporter.h"

#include <QtTest> // IWYU pragma: keep
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QIODevice>
#include <QObject>
#include <QSettings>
#include <QStandardPaths>
#include <QString>

using namespace elabtsaot;

class TestCrashReporter : public QObject {
  Q_OBJECT

 private slots:
  void initTestCase();
  void cleanupTestCase();
  void nothingWithoutAnswer();
  void onAndOff();
};

namespace {

QString folder() {
  return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/crashes";
}

bool addWaitingReport() {
  QFile report(folder() + "/reports/waiting.dmp");
  return report.open(QIODevice::WriteOnly) && report.write("dump") == 4;
}

} // namespace

void TestCrashReporter::initTestCase() {
  QCoreApplication::setOrganizationName("ELAB EPFL");
  QCoreApplication::setApplicationName("elab-tsaot-test");
  QSettings().clear();
  QDir(folder()).removeRecursively();
}

void TestCrashReporter::cleanupTestCase() {
  crashreporter::stop();
  QSettings().clear();
}

// Neither without an answer nor after a no: nothing starts, and what an
// earlier yes left behind goes
void TestCrashReporter::nothingWithoutAnswer() {
  QVERIFY(!crashreporter::start());
  QVERIFY(!QDir(folder()).exists());
  QVERIFY(QDir().mkpath(folder() + "/reports"));
  QVERIFY(addWaitingReport());
  QSettings settings;
  crashreporter::storeAnswer(settings, false);
  QVERIFY(!crashreporter::start());
  QVERIFY(!QDir(folder()).exists());
}

void TestCrashReporter::onAndOff() {
  qputenv("NOT_REALLY_A_SECRET", "canary");
  crashreporter::answer(true);
  QVERIFY(crashreporter::userAgreed(QSettings()));
  QVERIFY(crashreporter::reporting());
  QVERIFY(QDir(folder()).exists());
  QVERIFY(!qEnvironmentVariableIsSet("NOT_REALLY_A_SECRET"));

  // Off takes effect at once, and deletes the reports not sent yet
  QVERIFY(addWaitingReport());
  crashreporter::answer(false);
  QVERIFY(!crashreporter::userAgreed(QSettings()));
  QVERIFY(!crashreporter::reporting());
  QVERIFY(!QFile::exists(folder() + "/reports/waiting.dmp"));

  // And on again
  crashreporter::answer(true);
  QVERIFY(crashreporter::reporting());
}

QTEST_GUILESS_MAIN(TestCrashReporter)
#include "tst_crashreporter.moc"
