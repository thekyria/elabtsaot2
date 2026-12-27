
#include "gtdaeditor.h"
using namespace elabtsaot;

#include "tdengine.h"
#include "powersystem.h"
#include "scenario.h"
#include "auxiliary.h"
#include "precisiontimer.h"

#include "gtdaviewer.h"
#include "event.h"

#include <QToolBar>
#include <QAction>
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QBoxLayout>
#include <QIcon>
#include <QSpinBox>
#include <QSplitter>
#include <QWidget>

#include <cmath>
#include <vector>
using std::vector;
#include <map>
using std::map;
using std::pair;
using std::make_pair;
#include <iostream>
#include <cstddef>
using std::cout;
using std::endl;

GTDAEditor::GTDAEditor( PwsSchematicModel const* smd, TDEngine* const& tde,
                        QWidget *parent) :
    QSplitter(Qt::Vertical, parent),
    _tde(tde),
    _gav(new GTDAViewer(tde->getPws(), smd, this)){

  // ----- Toolbar -----
  auto* gtdaEditorToolbar = new QToolBar( this );
  addWidget( gtdaEditorToolbar );
  gtdaEditorToolbar->setFixedHeight(30);

  gtdaEditorToolbar->addSeparator(); // -----

  auto* clearGTDAEditorAct( new QAction( QIcon(),
                                          "Clear editor", gtdaEditorToolbar ) );
  gtdaEditorToolbar->addAction( clearGTDAEditorAct );
  connect(clearGTDAEditorAct, &QAction::triggered,
          this, &GTDAEditor::clearSlot);

  auto* branchStabCheckAct = new QAction( QIcon(),
                                   "Branch stability check", gtdaEditorToolbar);
  gtdaEditorToolbar->addAction( branchStabCheckAct );
  connect(branchStabCheckAct, &QAction::triggered,
          this, &GTDAEditor::branchStabCheckSlot);

  auto* cctCheckAct = new QAction( QIcon(),
                                      "CCT check", gtdaEditorToolbar );
  gtdaEditorToolbar->addAction( cctCheckAct );
  connect(cctCheckAct, &QAction::triggered,
          this, &GTDAEditor::cctCheckSlot);

  gtdaEditorToolbar->addSeparator(); // -----

  auto* zoomInAct = new QAction( QIcon(":/images/zoom-in.png"),
                                    "Zoom in", gtdaEditorToolbar );
  gtdaEditorToolbar->addAction( zoomInAct );
  connect(zoomInAct, &QAction::triggered, _gav, &GTDAViewer::zoomIn);

  auto* zoomOutAct = new QAction( QIcon(":/images/zoom-out.png"),
                                     "Zoom out", gtdaEditorToolbar );
  gtdaEditorToolbar->addAction( zoomOutAct );
  connect(zoomOutAct, &QAction::triggered, _gav, &GTDAViewer::zoomOut);

  auto* zoomFitAct = new QAction( QIcon(":/images/zoom-fit.png"),
                                     "Zoom fit", gtdaEditorToolbar );
  gtdaEditorToolbar->addAction( zoomFitAct );
  connect(zoomFitAct, &QAction::triggered, _gav, &GTDAViewer::zoomFit);

  gtdaEditorToolbar->addSeparator(); // -----

  // ----- GTDAViewer -----
  addWidget( _gav );

}

int GTDAEditor::init(){
  int const ans = _gav->init();
  if (ans) return 1;
  return 0;
}

void GTDAEditor::clearSlot(){
  _gav->enterIdleMode();
  return;
}

constexpr auto FAULTSTART = 0.0;
constexpr auto FAULTLOCATION = 0.5;
constexpr auto MAXFAULTTIME = 1.5;
constexpr auto SCESTOPTIME = FAULTSTART+MAXFAULTTIME+0.5;

void GTDAEditor::branchStabCheckSlot(){

  // Profiling timer
  PrecisionTimer timer;

  Powersystem const* pws(_tde->getPws());
  // Show dialog for the user to select parameters of the check
  double faultTime = NAN; // in sec
  bool trip(false);
  int ans = _branchStabCheckDialog(faultTime, trip);
  if ( ans ) return;

  // ----- Create scenarios corresponding to 3ph faults in the middle of -----
  // ----- the branches -----
  vector<Scenario> scenarios;
  for ( size_t k = 0 ; k != pws->getBranchCount() ; ++k ){
    unsigned int const brExtId = pws->getBranch(k)->extId;
    Scenario tempSce( k,
                      "Scenario for branch " + auxiliary::to_string(brExtId),
                      auxiliary::to_string(faultTime)
                        + " 3ph fault in the middle of branch "
                        + auxiliary::to_string(brExtId)
                        + (trip ? " with " : " without ") + "branch trip" );
    tempSce.set_stopTime(SCESTOPTIME);
    Event const evOn( "fault on", FAULTSTART, EVENT_ELEMENT_TYPE_BRANCH, brExtId,
                EVENT_EVENTTYPE_BRFAULT, true, FAULTLOCATION);
    Event const evOff( "fault off", FAULTSTART+faultTime, EVENT_ELEMENT_TYPE_BRANCH, brExtId,
                 EVENT_EVENTTYPE_BRFAULT, false, FAULTLOCATION );
    tempSce.insertEvent( evOn );
    tempSce.insertEvent( evOff );
    if ( trip ){
      Event const evTrip( "trip", FAULTSTART+faultTime, EVENT_ELEMENT_TYPE_BRANCH, brExtId,
                    EVENT_EVENTTYPE_BRTRIP, true );
      tempSce.insertEvent( evTrip );
    }
    scenarios.push_back(tempSce);
  }
  // DEBUG ------------
//  for ( size_t k = 0 ; k != scenarios.size() ; ++k ){
//    cout << "Scenario " << k << ": " << endl;
//    scenarios[k].display();
//  }
//  cout << endl;
  // END OF DEBUG -----

  // ----- Run stability check for the aforecreated scenarios -----
  timer.Start();
  vector<map<unsigned int,bool> > genStable;
  ans = _tde->checkStability(scenarios, genStable );
  double const elapsedTime = timer.Stop();
  // Check exit code
  if ( ans ){
    cout << "TD engine check stability failed with code " << ans << endl;
    return;
  }
  // Parse checkStability results
  map<unsigned int,map<unsigned int,bool> > brGenStab;
  for ( unsigned int k = 0 ; k != pws->getBranchCount() ; ++k ){
    unsigned int const brExtId = pws->getBranch(k)->extId;
    brGenStab[brExtId] = genStable[k];
  }

  // ----- Output results to console -----
  // Detailed (per gen) results
  // In the same time create brStab per-branch stability map
  map<unsigned int,bool> brStab;
  for (auto const& brEntry : brGenStab){
    bool brIsStable = true;
    cout << "Generator stability for branch " << brEntry.first << ": " << endl;
    for (auto const& genEntry : brEntry.second){
      cout << "gen" << genEntry.first << ": " << genEntry.second << "; ";
      if ( !genEntry.second )
        brIsStable = false;
    }
    cout << endl;
    // Update overally branch stability flag
    brStab[brEntry.first] = brIsStable;
  }
  // Comprehensive (per branch) results
  for (auto const& brEntry : brStab){
    cout << "Power system overall stability for branch " << brEntry.first << ": ";
    cout << brEntry.second << endl;
  }

  // ----- Update GTDAViewer GUI -----
  _gav->enterBrStabCheckMode( brGenStab );


  // Log elapsed time for the cctCheck
  cout << "Time elapsed for branch stability check: " << elapsedTime << " sec" << endl;

  return;
}

void GTDAEditor::cctCheckSlot(){

  // Profiling timer
  PrecisionTimer timer;

  // Spawn dialog to set CCT check precision
  double precision = 0.010; // in sec
  bool trip(false);
  double maxFaultTime(MAXFAULTTIME); // maximum fault time for the CCT bisection
                                // method (according to Lanz) set as the 3 phase
                                // fault OFF event of the scenario
  double sceStopTime(SCESTOPTIME);
  int ans = _cctCheckDialog( precision, trip, maxFaultTime, sceStopTime );
  if ( ans ) return;

  // ----- Create scenarios corresponding to 3ph faults in the middle of -----
  // ----- the branches -----
  Powersystem const* pws(_tde->getPws());
  vector<Scenario> scenarios;
  for ( size_t k = 0 ; k != pws->getBranchCount() ; ++k ){
    unsigned int const brExtId = pws->getBranch(k)->extId;
    Scenario tempSce( k,
                      "Scenario for branch " + auxiliary::to_string(brExtId),
                      "CCT for 3ph fault in the middle of branch "
                        + auxiliary::to_string(brExtId)
                        + (trip ? " with " : " without ") + "branch trip" );
    tempSce.set_stopTime(sceStopTime);
    Event const evOn( "fault on", FAULTSTART, EVENT_ELEMENT_TYPE_BRANCH, brExtId,
                EVENT_EVENTTYPE_BRFAULT, true, FAULTLOCATION );
    Event const evOff( "fault off", FAULTSTART+maxFaultTime, EVENT_ELEMENT_TYPE_BRANCH, brExtId,
                 EVENT_EVENTTYPE_BRFAULT, false, FAULTLOCATION );
    tempSce.insertEvent( evOn );
    tempSce.insertEvent( evOff );
    if ( trip ){
      Event const evTrip( "trip", FAULTSTART+maxFaultTime, EVENT_ELEMENT_TYPE_BRANCH, brExtId,
                    EVENT_EVENTTYPE_BRTRIP, true );
      tempSce.insertEvent( evTrip );
    }
    scenarios.push_back(tempSce);
  }
  // DEBUG ------------
//  for ( size_t k = 0 ; k != scenarios.size() ; ++k ){
//    cout << "Scenario " << k << ": " << endl;
//    scenarios[k].display();
//  }
//  cout << endl;
  // END OF DEBUG -----

  // Run checkCCT algorithm proper
  vector<double> cctMin, cctMax;
  timer.Start();
  ans = _tde->checkCCT(scenarios, precision, cctMin, cctMax);
  double const elapsedTime = timer.Stop();
  if (ans){
    cout << "CheckCCT failed with code " << ans << endl;
    return;
  }

  // ----- Parse results and output detailedly to console -----
  map<unsigned int, pair<double,double> > cctMap;
  for ( size_t k = 0 ; k != pws->getBranchCount() ; ++k ){
    unsigned int const brExtId = pws->getBranch(k)->extId;
    cctMap[brExtId] = make_pair(cctMin[k], cctMax[k]);
  }
  for (auto const& brEntry : cctMap){
    cout << "CCT for branch " << brEntry.first << ": ";
    cout << brEntry.second.first << " - " << brEntry.second.second << endl;
  }

  // ----- Update GTDAViewer GUI -----
  _gav->enterCCTCheckMode( cctMap );

  // Log elapsed time for the cctCheck
  cout << "Time elapsed for CCT check: " << elapsedTime << " sec" << endl;

  return;
}

int GTDAEditor::_branchStabCheckDialog(double& faultTime, bool& trip) const{

  // Create dialog
  auto* dialog = new QDialog();
  dialog->setWindowTitle("Branch stability check dialog");
  auto* mainLay = new QVBoxLayout();
  dialog->setLayout(mainLay);

  auto* faultTimeLay(new QHBoxLayout());
  mainLay->addLayout(faultTimeLay);
  faultTimeLay->addWidget( new QLabel("3ph fault on time [ms]:") );
  auto* faultTimeForm(new QDoubleSpinBox(dialog));
  faultTimeLay->addWidget(faultTimeForm);
  faultTimeForm->setRange(0.0, 1500.0);
  faultTimeForm->setDecimals(0);
  faultTimeForm->setSingleStep( 10.0 );
  faultTimeForm->setValue( 200.0 );

  auto* tripLay(new QHBoxLayout());
  mainLay->addLayout(tripLay);
  tripLay->addWidget( new QLabel("Post-fault trip branch:") );
  auto* tripForm(new QCheckBox(dialog) );
  tripLay->addWidget(tripForm);
  tripForm->setChecked(true);

  // Buttons
  auto *layoutButtons = new QHBoxLayout();
  mainLay->addLayout( layoutButtons );
  auto *ok =  new QPushButton("Ok");
  layoutButtons->addWidget( ok );
  connect(ok, &QPushButton::clicked, dialog, &QDialog::accept);
  auto *cancel = new QPushButton("Cancel");
  layoutButtons->addWidget( cancel );
  connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);

  // Execute dialog
  if ( dialog->exec() ){
    // Dialog executed properly
    faultTime = faultTimeForm->value()/1000.0;
    trip = tripForm->isChecked();
    return 0;

  } else {
    // Dialog failed
    return 1;
  }
  return 0;
}

int GTDAEditor::_cctCheckDialog( double& precision,
                                 bool& trip,
                                 double& maxFaultTime,
                                 double& sceStopTime ) const{

  // Create dialog
  auto* dialog = new QDialog();
  dialog->setWindowTitle("CCT check dialog");
  auto* mainLay = new QVBoxLayout();
  dialog->setLayout(mainLay);

  auto* precisionLay( new QHBoxLayout() );
  mainLay->addLayout( precisionLay );
  auto* precisionLabel( new QLabel("Precision (cctMax - cctMin) [msec]"));
  precisionLay->addWidget( precisionLabel );
  auto* precisionForm( new QDoubleSpinBox(dialog) );
  precisionLay->addWidget( precisionForm );
  precisionForm->setRange( 1.0, 999.0 );
  precisionForm->setDecimals( 0 );
  precisionForm->setValue( 1000*precision );

  auto* tripLay(new QHBoxLayout());
  mainLay->addLayout(tripLay);
  tripLay->addWidget( new QLabel("Post-fault trip branch:"));
  auto* tripForm(new QCheckBox(dialog) );
  tripLay->addWidget(tripForm);
  tripForm->setChecked(true);

  auto* maxFaultTimeLay(new QHBoxLayout());
  mainLay->addLayout(maxFaultTimeLay);
  maxFaultTimeLay->addWidget(new QLabel("Max fault time [sec]:"));
  auto* maxFaultTimeForm(new QDoubleSpinBox(dialog));
  maxFaultTimeLay->addWidget(maxFaultTimeForm);
  maxFaultTimeForm->setDecimals(3);
  maxFaultTimeForm->setRange(0.001,5.000);
  maxFaultTimeForm->setValue( maxFaultTime );

  auto* sceStopTimeLay(new QHBoxLayout());
  mainLay->addLayout(sceStopTimeLay);
  sceStopTimeLay->addWidget(new QLabel("Simulation time [sec]:"));
  auto* sceStopTimeForm(new QDoubleSpinBox(dialog));
  sceStopTimeLay->addWidget(sceStopTimeForm);
  sceStopTimeForm->setDecimals(3);
  sceStopTimeForm->setRange(1.500,10.000);
  sceStopTimeForm->setValue( sceStopTime );

  // Buttons
  auto *layoutButtons = new QHBoxLayout();
  mainLay->addLayout( layoutButtons );
  auto *ok =  new QPushButton("Ok");
  layoutButtons->addWidget( ok );
  connect(ok, &QPushButton::clicked, dialog, &QDialog::accept);
  auto *cancel = new QPushButton("Cancel");
  layoutButtons->addWidget( cancel );
  connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);

  // Execute dialog
  if ( dialog->exec() ){
    // Dialog executed properly
    precision = precisionForm->value()/1000;
    trip = tripForm->isChecked();
    maxFaultTime = maxFaultTimeForm->value();
    sceStopTime = sceStopTimeForm->value();
    return 0;

  } else {
    // Dialog failed
    return 1;
  }
  return 0;
}
