
#include "importerexporter.h"

#include "powersystem.h"
#include "emulator.h"

#include "ssengine.h"
#include "moteurrenard.h"
#include "moteurlapack.h"
#include "moteurfengtian.h"

#include "tdengine.h"
#include "tdemulator.h"
#include "simulator_sw.h"
#include "scenarioset.h"
#include "tdresultsbank.h"

#include "mainwindow.h"
#include "crashreporter.h"
#include "usagestats.h"
#include "versioninfo.h"
using namespace elabtsaot;

#include <QDebug>
#include <QApplication>
#include <QIcon>
#include <QSettings>
#include <QTimer>
#include <QCoreApplication>

#include <iostream>
#include <string>

int main(int argc, char *argv[]){

  int ans = 0;

  // First, so that a crash during start-up is reported too. The names say where
  // the settings are.
  QCoreApplication::setOrganizationName("ELAB EPFL");
  QCoreApplication::setApplicationName("elab-tsaot");
  QCoreApplication::setApplicationVersion(versioninfo::application());
  crashreporter::start();

  // ----- Initialize backend components -----
  qDebug() << "Creating powersystem ... ";
  auto* pws( new Powersystem("unnamed power system", 100, 50) );

  qDebug() << "Creating hardware platform representation ... ";
  auto* emu(new Emulator(pws));
  qDebug() << "Initializing hardware platform representation ... ";
  ans = emu->init(EMU_OPTYPE_TD);
  if (ans) qDebug() << "Hardware platform representation init failed: " << ans;

  // Steady state engines
  qDebug() << "Creating SSEngine 'MoteurRenard' ... ";
  auto* sse_mrn( new MoteurRenard() );
  qDebug() << "Creating SSEngine 'MoteurLapack' ... ";
  auto* sse_mlp( new MoteurLapack() );
  qDebug() << "Creating SSEngine 'MoteurFengtian' ... ";
  auto* sse_fen( new MoteurFengtian(emu, nullptr) );

  qDebug() << "Setting SSEngine ptr ... ";
  SSEngine* sse(sse_mrn);

  // Time domain engines
  qDebug() << "Creating TDEngine 'TDEmulator' ... ";
  auto* tde_hwe( new TDEmulator(pws, emu, nullptr) );

  qDebug() << "Creating TDEngine 'Simulator_hw' ... ";
  auto* tde_swe( new Simulator_sw(pws, nullptr) );

  qDebug() << "Setting TDEngine ptr ... ";
  TDEngine* tde( tde_hwe );

  qDebug() << "Creating scenario set ... ";
  auto* scs( new ScenarioSet() );

  qDebug() << "Creating TD results bank ... ";
  auto* trb( new TDResultsBank() );

  //! ----- Fire up a Qt application -----
  // Initialize resources
  Q_INIT_RESOURCE(elab_tsaot2);
  // Set up app parameters
  QApplication app(argc, argv);
  app.setWindowIcon( QIcon(":/images/elab-tsaot_logo.png") );
  // Create an application object and show it
  auto* mainWindow(new MainWindow(pws, emu,
                                        sse, sse_mrn, sse_mlp, sse_fen,
                                        tde, tde_hwe, tde_swe, scs, trb));
  mainWindow->show();

  // The notice about usage statistics until the user has closed it once
  UsageStats* const usage = mainWindow->usageStats();
  if (usage->available() && !usage->answered())
    mainWindow->showUsageStats();
  usage->record("app_started"); // does nothing before the notice is closed
  usage->flush();               // what earlier runs left waiting

  // Ask about crash reports until the user answers. Opened last, so on top
  if (crashreporter::available() && !crashreporter::userAnswered(QSettings()))
    mainWindow->showCrashReports();

  // The versions, also in the window's console
  std::string const cyusbVersion = versioninfo::cyusb();
  std::cout << "elab-tsaot2 " << versioninfo::application() << ", CyUSB library "
            << (cyusbVersion.empty() ? "not built in" : cyusbVersion) << std::endl;

  // For start-up checks: with ELABTSAOT2_QUIT_AFTER_MS set, quit after that
  // many milliseconds, so the app exits normally and leak checkers can run.
  bool quitAfterOk = false;
  const int quitAfterMs = qEnvironmentVariableIntValue("ELABTSAOT2_QUIT_AFTER_MS",
                                                       &quitAfterOk);
  if (quitAfterOk && quitAfterMs >= 0)
    QTimer::singleShot(quitAfterMs, &app, &QCoreApplication::quit);

  // For testing the crash reports: with ELABTSAOT2_TEST_CRASH set, crash once
  // the application runs. Does nothing unless crashes are reported.
  if (qEnvironmentVariableIsSet("ELABTSAOT2_TEST_CRASH"))
    QTimer::singleShot(0, &app, &crashreporter::testCrash);

  // Application is event-driven
  ans = app.exec();

  // Garbage collection. The window goes first, as its editors use the
  // backend objects below.
  delete mainWindow;
  delete pws;
  delete emu;
  delete sse_mrn;
  delete sse_mlp;
  delete sse_fen;
  delete tde_hwe;
  delete tde_swe;
  delete scs;
  delete trb;

  crashreporter::stop();
  return ans;
}
