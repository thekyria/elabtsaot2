
#include "mainwindow.h"
using namespace elabtsaot;

#include "importerexporter.h"
#include "powersystem.h"
#include "emulator.h"

#include "scenarioset.h"
#include "tdresultsbank.h"
#include "tdemulator.h"
#include "simulator_sw.h"

#include "aboutdialog.h"
#include "crashreporter.h"
#include "crashreportsdialog.h"
#include "guiauxiliary.h"
#include "sidepane.h"
#include "usagestats.h"
#include "usagestatsdialog.h"
#include "console.h"
#include "powersystemeditor.h"
  #include "pwsschematicmodel.h"
#include "ssanalysiseditor.h"
#include "scenarioeditor.h"
#include "tdanalysiseditor.h"
#include "communicationeditor.h"
#include "calibrationeditor.h"
#include "mappereditor.h"
#include "fittereditor.h"
#include "auxiliaryeditor.h"

#include <QLayout>
#include <QTextEdit>
#include <QMenuBar>
#include <QMenu>
#include <QFileDialog>
#include <QLabel>
#include <QDebug>
#include <QSplitter>
#include <QStackedWidget>
#include <QFileInfo>
#include <QFrame>
#include <QObject>
#include <QSettings>

#include <iostream>
#include <string>
using std::cout;
using std::endl;
using std::string;

enum MWShowEditor{
  MWSHOW_SPLASH = 0,
  MWSHOW_NET    = 1,
  MWSHOW_SSANL  = 2,
  MWSHOW_SCE    = 3,
  MWSHOW_TDANL  = 4,
  MWSHOW_COM    = 5,
  MWSHOW_CAL    = 6,
  MWSHOW_MAP    = 7,
  MWSHOW_FIT    = 8,
  MWSHOW_AUX    = 9
};

MainWindow::MainWindow(Powersystem*& pws,
                       Emulator* emu,
                       SSEngine*& sse,
                       MoteurRenard* sse_mrn,
                       MoteurLapack* sse_mlp,
                       MoteurFengtian* sse_fen,
                       TDEngine*& tde,
                       TDEmulator* tde_hwe,
                       Simulator_sw*& tde_swe,
                       ScenarioSet* scs,
                       TDResultsBank* trb) :
    _pws(pws),
    _emu(emu),
    _scs(scs){

  // ----- Initialize the components -----
  _usage = UsageStats::forApplication(this);
  _con = new Console(this);    // required for calls to 'cout<<'
  tde_hwe->setLogger( _con ); // redirect Logger of tde_hwe to _con
  tde_swe->setLogger( _con );  // redirect Logger of tde_swe to _con


  _sip = new SidePane(this);
  connect(_sip, &SidePane::buttonSplash_clicked,
          this, &MainWindow::showSplash);
  connect(_sip, &SidePane::buttonPowersystem_clicked,
          this, &MainWindow::showPowersystem);
  connect(_sip, &SidePane::buttonSSAnalysis_clicked,
          this, &MainWindow::showSSAnalysis);
  connect(_sip, &SidePane::buttonScenarios_clicked,
          this, &MainWindow::showScenarios);
  connect(_sip, &SidePane::buttonTDAnalysis_clicked,
          this, &MainWindow::showTDAnalysis);
  connect(_sip, &SidePane::buttonCommunication_clicked,
          this, &MainWindow::showCommunication);
  connect(_sip, &SidePane::buttonCalibration_clicked,
          this, &MainWindow::showCalibration);
  connect(_sip, &SidePane::buttonMapper_clicked,
          this, &MainWindow::showMapper);
  connect(_sip, &SidePane::buttonFitter_clicked,
          this, &MainWindow::showFitter);
  connect(_sip, &SidePane::buttonAuxiliary_clicked,
          this, &MainWindow::showAuxiliary);
  _net = new PowersystemEditor( _pws, _emu->mmd(), this );
  _net->init();
  _ssAnl = new SSAnalysisEditor( _pws, sse, sse_mrn, sse_mlp, sse_fen, this );
  _sce = new ScenarioEditor( _scs, _pws, this );
  _tdAnl = new TDAnalysisEditor( _net->smd(), _scs, tde, tde_hwe, tde_swe, trb, this );
  // Hardware related editors
  _com = new CommunicationEditor( _emu, this );
  connect(_com, &CommunicationEditor::usbChanged, this, &MainWindow::usbChangedSlot);
  connect(_com, &CommunicationEditor::emuChanged, this, &MainWindow::emuChangedSlot);
  _cal = new CalibrationEditor( _emu, _con );
  _map = new MapperEditor( _emu, this );
  _fit = new FitterEditor( _emu, this );
  _aux = new AuxiliaryEditor( _emu, tde_hwe, sse_fen, this );
  _com->autoAssignSlicesToDevicesSlot();

  // ----- Initialize the menus  -----
  // File menu
  QMenu* fileMenu = menuBar()->addMenu("File");
  auto* loadAct = new QAction( "Load", this);
  connect(loadAct, &QAction::triggered, this, &MainWindow::loadSlot);
  fileMenu->addAction( loadAct );

  auto* exitAct = new QAction( "Exit", this);
  connect(exitAct, &QAction::triggered, this, &MainWindow::close);
  fileMenu->addAction( exitAct );

  // Project menu
  QMenu* projectMenu = menuBar()->addMenu("Project");
  auto* importPowersystemAct  = new QAction( "Import Powersystem", this );
  projectMenu->addAction( importPowersystemAct );
  connect(importPowersystemAct, &QAction::triggered,
          this, &MainWindow::importPowersystemSlot);

  auto* importSchematicAct = new QAction( "Import Schematic", this );
  projectMenu->addAction( importSchematicAct );
  connect(importSchematicAct, &QAction::triggered,
          this, &MainWindow::importSchematicSlot);

  auto* importMappingAct = new QAction( "Import Mapping", this );
  projectMenu->addAction( importMappingAct );
  connect(importMappingAct, &QAction::triggered,
          this, &MainWindow::importMappingSlot);

  auto* importScenarioSetAct = new QAction( "Import Scenario Set", this );
  projectMenu->addAction( importScenarioSetAct );
  connect(importScenarioSetAct, &QAction::triggered,
          this, &MainWindow::importScenarioSetSlot);

  auto* importCalibrationValuesAct = new QAction( "Import Calibration Values", this );
  projectMenu->addAction( importCalibrationValuesAct );
  connect(importCalibrationValuesAct, &QAction::triggered,
          this, &MainWindow::importCalibrationSlot);

  projectMenu->addSeparator();

  auto* exportPowersystemAct  = new QAction( "Export Powersystem", this );
  projectMenu->addAction( exportPowersystemAct );
  connect(exportPowersystemAct, &QAction::triggered,
          this, &MainWindow::exportPowersystemSlot);

  auto* exportSchematicAct = new QAction( "Export Schematic", this );
  projectMenu->addAction( exportSchematicAct );
  connect(exportSchematicAct, &QAction::triggered,
          this, &MainWindow::exportSchematicSlot);

  auto* exportMappingAct = new QAction( "Export Mapping", this );
  projectMenu->addAction( exportMappingAct );
  connect(exportMappingAct, &QAction::triggered,
          this, &MainWindow::exportMappingSlot);

  auto* exportScenarioSetAct = new QAction( "Export Scenario Set", this );
  projectMenu->addAction( exportScenarioSetAct );
  connect(exportScenarioSetAct, &QAction::triggered,
          this, &MainWindow::exportScenarioSetSlot);

  auto* exportCalibrationValuesAct = new QAction( "Export Calibration Values", this );
  projectMenu->addAction( exportCalibrationValuesAct );
  connect(exportCalibrationValuesAct, &QAction::triggered,
          this, &MainWindow::exportCalibrationSlot);

  // Help menu
  QMenu* helpMenu = menuBar()->addMenu("Help");
  auto* aboutAct = new QAction( "About", this );
  helpMenu->addAction( aboutAct );
  connect(aboutAct, &QAction::triggered,
          this, [this]{ AboutDialog(this).exec(); });
  if (crashreporter::available()) {
    auto* crashReportsAct = new QAction( "Crash reports", this );
    helpMenu->addAction( crashReportsAct );
    connect(crashReportsAct, &QAction::triggered,
            this, &MainWindow::showCrashReports);
  }
  if (_usage->available()) {
    auto* usageStatsAct = new QAction( "Usage statistics", this );
    helpMenu->addAction( usageStatsAct );
    connect(usageStatsAct, &QAction::triggered,
            this, &MainWindow::showUsageStats);
  }


  // ----- Initialize graphical layout -----
  auto* mainVerticalSplitter = new QSplitter( Qt::Vertical, this );
  auto* topHorizontalSplitter = new QSplitter( Qt::Horizontal, this );
  mainVerticalSplitter->setChildrenCollapsible(false);

  setCentralWidget( mainVerticalSplitter );
  mainVerticalSplitter->addWidget( topHorizontalSplitter );
  mainVerticalSplitter->addWidget( _con );

  topHorizontalSplitter->addWidget( _sip );

  // StackedWidget that shows the currently visible windows
  topStack = new QStackedWidget( this );
  topHorizontalSplitter->addWidget( topStack );

  /* Indexes of topStack internal list widgets
    0 | splash | splash screen
    1 | _net   | power system editor
    2 | _ssAnl | Steady State analysis editor
    3 | _sce   | scenario editor
    4 | _tdAnl | Time Domain analysis editor
    5 | _com   | communication editor
    6 | _cal   | calibration editor
    7 | _map   | mapper editor
    8 | _fit   | fitter editor
    9 | _aux   | auxiliary editor             */
  auto* splash = new QFrame( this ); // Splash screen -> 0
  topStack->addWidget( splash );
  splash->setFrameStyle( QFrame::StyledPanel );
  splash->setStyleSheet( "background-image: url(:/images/splash.png);"
                         "background-position: center center;"
                         "background-repeat: no-repeat;" );
  topStack->addWidget( _net );   // powersystem editor -> 1
  topStack->addWidget( _ssAnl ); // steady state analysis editor -> 2
  topStack->addWidget( _sce );   // scenario editor -> 3
  topStack->addWidget( _tdAnl ); // analysis editor -> 4
  // Hardware specific editors
  topStack->addWidget( _com );   // communication editor -> 5
  topStack->addWidget( _cal );   // calibration editor -> 6
  topStack->addWidget( _map );   // mapper editor -> 7
  topStack->addWidget( _fit );   // fitter editor -> 8
  topStack->addWidget( _aux );   // auxiliary editor -> 9

  // ---------------------------------------------------------------------------
  // ----- Finalize initialization -----
  showSplash();
  // Set some parameters of the window
  setWindowTitle("Power Network Emulator");
  showMaximized();
  setMinimumSize(800,600);
  cout << "Welcome to power network emulator." << endl;
}

MainWindow::~MainWindow() = default;

ScenarioEditor* MainWindow::sce(){ return _sce; }
UsageStats* MainWindow::usageStats(){ return _usage; }

void MainWindow::showUsageStats(){

  // open() instead of exec(), so that the application goes on starting
  auto* dialog = new UsageStatsDialog(_usage->enabled(), this);
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  connect(dialog, &UsageStatsDialog::answered, this, [this](bool on){
    bool const first = !_usage->answered();
    _usage->setEnabled(on);
    // The start that showed the notice counts too
    if (first) _usage->record("app_started");
    _usage->flush();
  });
  dialog->open();
}

void MainWindow::showCrashReports(){

  using Answer = CrashReportsDialog::Answer;
  QSettings const settings;
  Answer before = Answer::NONE;
  if (crashreporter::userAnswered(settings))
    before = crashreporter::userAgreed(settings) ? Answer::SEND : Answer::DO_NOT_SEND;

  // open() instead of exec(), so that the application goes on starting
  auto* dialog = new CrashReportsDialog(before, this);
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  connect(dialog, &CrashReportsDialog::answered, this, &crashreporter::answer);
  dialog->open();
}

void MainWindow::showSplash(){ topStack->setCurrentIndex(MWSHOW_SPLASH); }
void MainWindow::showPowersystem(){ showView(MWSHOW_NET, "powersystem"); }
void MainWindow::showSSAnalysis(){ showView(MWSHOW_SSANL, "ss_analysis"); }
void MainWindow::showScenarios(){ showView(MWSHOW_SCE, "scenarios"); }
void MainWindow::showTDAnalysis(){ showView(MWSHOW_TDANL, "td_analysis"); }

void MainWindow::showCommunication(){ showView(MWSHOW_COM, "communication"); }
void MainWindow::showCalibration(){ showView(MWSHOW_CAL, "calibration"); }
void MainWindow::showMapper(){ showView(MWSHOW_MAP, "mapper"); }
void MainWindow::showFitter(){ showView(MWSHOW_FIT, "fitter"); }
void MainWindow::showAuxiliary(){ showView(MWSHOW_AUX, "auxiliary"); }

void MainWindow::showView(int index, char const* name){
  topStack->setCurrentIndex(index);
  _usage->record("view_opened", name);
}

void MainWindow::loadSlot(){

  // Ask for project filename
  QString const filename = guiauxiliary::askFileName("etp", true);
  if (filename.isEmpty()) return;

  // Parse project file and determine pws, map and scs filenames
  string pwsfilename, schfilename, mapfilename, scsfilename;
  int const ans = io::importProject( filename.toStdString(),
                               pwsfilename,
                               schfilename,
                               mapfilename,
                               scsfilename );
  if (!ans){
    cout << "Project files determined:" << endl;
    cout << " .. pws = " << pwsfilename << endl;
    cout << " .. sch = " << schfilename << endl;
    cout << " .. map = " << mapfilename << endl;
    cout << " .. scs = " << scsfilename << endl;
  } else {
    cout << "Invalid project file! error code:" << ans << endl;
    return;
  }

  // Check whether the files really exist
  QFileInfo const pwsinfo(QString::fromStdString(pwsfilename));
  if ( pwsinfo.exists() ){
    importPowersystem( QString::fromStdString(pwsfilename) );
  }
  QFileInfo const schinfo(QString::fromStdString(schfilename));
  if ( schinfo.exists() ){
    importSchematic( QString::fromStdString(schfilename) );
  }
  QFileInfo const mapinfo(QString::fromStdString(mapfilename));
  if ( mapinfo.exists() ){
    importMapping( QString::fromStdString(mapfilename) );
  }
  QFileInfo const scsinfo(QString::fromStdString(scsfilename));
  if ( scsinfo.exists() ){
    importScenarioSet( QString::fromStdString(scsfilename) );
  }
}

void MainWindow::importPowersystemSlot(){
  QString const filename = guiauxiliary::askFileName("xml", true);
  if (filename.isEmpty()) return;
  return importPowersystem(filename);
}

void MainWindow::importSchematicSlot(){
  QString const filename = guiauxiliary::askFileName("xml", true);
  if (filename.isEmpty()) return;
  return importSchematic(filename);
}

void MainWindow::importMappingSlot(){
  QString const filename = guiauxiliary::askFileName("xml", true);
  if (filename.isEmpty()) return;
  return importMapping(filename);
}

void MainWindow::importScenarioSetSlot(){
  QString const filename = guiauxiliary::askFileName("xml", true);
  if (filename.isEmpty()) return;
  return importScenarioSet(filename);
}

void MainWindow::importCalibrationSlot(){
  QString const filename = guiauxiliary::askFileName("xml", true);
  if (filename.isEmpty()) return;
  return importCalibrationValues(filename);
}

void MainWindow::exportPowersystemSlot(){
  QString const filename = guiauxiliary::askFileName("xml", false);
  if (filename.isEmpty()) return;

  int const ans = io::exportPowersystem( filename.toStdString(), _pws );
  if (ans) cout << "Error exporting topology." << endl;
  else     cout << "Topology exported successfully." << endl;
}

void MainWindow::exportSchematicSlot(){
  QString const filename = guiauxiliary::askFileName("xml", false);
  if (filename.isEmpty()) return;

  int const ans = io::exportSchematic( filename.toStdString(), _net->smd() );
  if (ans) cout << "Error exporting schematic." << endl;
  else     cout << "Schematic exported successfully." << endl;
}

void MainWindow::exportMappingSlot(){
  QString const filename = guiauxiliary::askFileName("xml", false);
  if (filename.isEmpty()) return;

  int const ans = io::exportMapping( filename.toStdString(), _emu->mmd() );
  if (ans) cout << "Error exporting mapping." << endl;
  else     cout << "Mapping exported successfully." << endl;
}

void MainWindow::exportScenarioSetSlot(){
  QString const filename = guiauxiliary::askFileName("xml", false);
  if (filename.isEmpty()) return;

  int const ans = io::exportScenarioSet( filename.toStdString(), _scs );
  if (ans) cout << "Error exporting scenario set." << endl;
  else     cout << "Scenario set exported successfully." << endl;
}

void MainWindow::exportCalibrationSlot(){

  QString const filename = guiauxiliary::askFileName("xml", false);
  if (filename.isEmpty()) return;

  int const ans = io::exportCalibrationValues(filename.toStdString(), _cal );
  if (ans) cout << "Error exporting calibration values:" << ans << endl;
  else     cout << "Calibration values exported successfully." << endl;
}

void MainWindow::usbChangedSlot(){
  // Update calibration editor (directly bound to the emulator)
  int const ans = _cal->init();
  if (ans) cout << "Updating calibration editor failed with code " << ans << endl;
  else     cout << "Calibration editor successfully updated" << endl;
}

void MainWindow::emuChangedSlot(bool complete){
  // If change in the emulator is complete reinitialize mapper and fitter
  // editors (rebuild the respective GUI)
  if (complete){
    // Update calibration editor (directly bound to the emulator)
    _cal->init();
    _cal->updt();

    // Reinitialize mapper editor (directly bound to emulator)
    int ans = _map->init();
    if (ans) cout << "Updating mapper editor failed with code " << ans << endl;
    else     cout << "Mapper editor successfully updated" << endl;

    // Reinitialize fitter editor (directly bound to emulator)
    ans = _fit->init();
    if (ans) cout << "Updating fitter editor failed with code " << ans << endl;
    else     cout << "Fitter editor successfully updated" << endl;
  }

  // Else, just update the fitter editor to incorporate any changes
  else {
    _cal->updt();
//    _cal->init();
    _fit->updt();
  }
}

void MainWindow::importPowersystem( QString const& filename ){
  int ans = 0;
  // ----- Update backend components -----
  // Import Powersystem proper - update Powersystem _pws
  ans = io::importPowersystem( filename.toStdString(), _pws );
  if( ans ){
    cout << "Error importing powersystem " << ans << endl;
    return;
  }
  // Initialize _emu
  ans = _emu->set_pws( _pws );
  if ( ans ){
    cout << "Hardware emulator representation powersystem change error " << ans << endl;
    return;
  }

  // ----- Update frontend (GUI) components -----
  // Re-initialize _net - also initializes _net.smd
  ans = _net->init();
  if ( ans ){
    cout << "Powersystem editor initialization error " << ans << endl;
    return;
  }
  // Update SSAnalysisEditor - according to _pws changes
  _ssAnl->updt();
  // Update MapperEditor _map - according to _emu.mmd changes
  _map->updt();
  // Initialize TDAnalysisEditor - for updating the GTDEditor
  ans = _tdAnl->init();
  if ( ans ){
    cout << "Analysis editor initialization error " << ans << endl;
    return;
  }

  cout << "Powersystem imported successfully." << endl;
  return;
}

void MainWindow::importSchematic( QString const& filename ){
  // Import schematic model proper to a temporary object
  auto* tempSmd = new PwsSchematicModel( _pws );
  int ans = io::importSchematic( filename.toStdString(), tempSmd );
  if ( ans ){
    cout << "Error importing schematic " << ans << endl;
    return;
  }
  // Reinitialize the powersystem editor with the new schematic model object
  ans = _net->init( tempSmd );
  if ( ans ){
    cout << "Error incorporating schematic model changes "
         << "into the powersystem editor " << ans << endl;
    return;
  }

  cout << "Schematic imported successfully." << endl;
}

void MainWindow::importMapping(const QString& filename){
  int ans = 0;
  // ----- Update backend components -----
  // Import mmd proper
//  mmd->clear();
  ans = io::importMapping( filename.toStdString(), _emu->mmd(), _emu->emuhw(), _pws );
  if ( ans ){
    cout << "Error importing mapping " << ans << endl;
    return;
  }
  ans = _emu->validateMapping();
  if ( ans ) cout << "Mapping validation failed with code " << ans << endl;

  // ----- Update frontend (GUI) components -----
  _map->updt(); // Update MapperEditor _map - according to mmd changes

  cout << "Mapping imported successfully." << endl;
}

void MainWindow::importScenarioSet( QString const& filename ){
  int ans = 0;
  // ----- Update backend components -----
  ans = io::importScenarioSet( filename.toStdString(), _scs );
  if ( ans ){
    cout << "Importing scenario set failed with exit code " << ans << endl;
    return;
  }

  // ----- Update frontend (GUI) components -----
  _sce->updt(); // Update ScenarioEditor _map - according to _scs changes

  cout << "Scenario set imported successfully." << endl;
}

void MainWindow::importCalibrationValues( QString const& filename ){

  // ----- Update backend components -----
  // Import raw calibration values into CalibrationEditor stores
  int const ans = io::importCalibrationValues(filename.toStdString(), _cal);
  if (ans){
    cout << "Importing calibration values failed with code " << ans << endl;
    return;
  }
  cout << "Raw calibration values were imported successfully." << endl;

  // Parse raw calibration results & copy them into the real (global) EmulatorHw
  // (The following is done through the CalibrationEditor, and so, updates the
  // GUI ass well)
  _cal->calibrationSetterSlot();
  cout << "Calibrating the emulator completed" << endl;
}
