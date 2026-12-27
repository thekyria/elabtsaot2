
#include "autogeneratescenariosdialog.h"
using namespace elabtsaot;

#include <QDialog>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QBoxLayout>
#include <QObject>
#include <QWidget>

constexpr auto FAULTSTART = 2.0; // set to 0.0, for faster scenarios
constexpr auto FAULTSTOP = 2.2; // set to 0.2, for faster scenarios

AutoGenerateScenariosDialog::
AutoGenerateScenariosDialog( double& scenarioStopTime,
                             bool& trip,
                             bool& ignoreLowZBranches,
                             double& faultLocation,
                             double& faultStart,
                             double& faultStop,
                             QWidget* parent ) :
  QObject(parent), _scenarioStopTime(scenarioStopTime),
  _trip(trip), _ignoreLowZBranches(ignoreLowZBranches),
  _faultLocation(faultLocation),
  _faultStart(faultStart),
  _faultStop(faultStop){}

int AutoGenerateScenariosDialog::exec(){

  auto* dialog = new QDialog();
  dialog->setWindowTitle("Auto generate scenarios");
  auto* mainLay = new QVBoxLayout();
  dialog->setLayout( mainLay );

  // Scenario stop time
  auto* sceStopLay( new QHBoxLayout() );
  mainLay->addLayout( sceStopLay );
  auto* sceStopLabel( new QLabel("Scenario stop [sec]") );
  sceStopLay->addWidget( sceStopLabel );
  sceStopForm = new QDoubleSpinBox(dialog);
  sceStopLay->addWidget( sceStopForm );
  sceStopForm->setDecimals( 3 );
  sceStopForm->setRange( 0.001,100.000 );
  sceStopForm->setValue( 4.000 );
  connect(sceStopForm, qOverload<double>(&QDoubleSpinBox::valueChanged),
          this, &AutoGenerateScenariosDialog::sceStopChanged);

  // Trip
  auto* tripLay( new QHBoxLayout() );
  mainLay->addLayout( tripLay );
  auto* tripLabel( new QLabel("Trip", dialog) );
  tripLay->addWidget( tripLabel );
  auto* tripCheck( new QCheckBox(dialog) );
  tripLay->addWidget( tripCheck );
  tripCheck->setChecked( false );

  // Ignore low-Z branches
  auto* lowZLay( new QHBoxLayout() );
  mainLay->addLayout( lowZLay );
  auto* lowZLabel( new QLabel("Ignore low-Z branches", dialog) );
  lowZLay->addWidget( lowZLabel );
  auto* lowZCheck( new QCheckBox(dialog) );
  lowZLay->addWidget( lowZCheck );
  lowZCheck->setChecked( true );

  // Fault location
  auto* faultLocationLay( new QHBoxLayout() );
  mainLay->addLayout( faultLocationLay );
  auto* faultLocationLabel( new QLabel("Fault location", dialog) );
  faultLocationLay->addWidget( faultLocationLabel );
  auto* faultLocationRandomCheck( new QCheckBox("Random", dialog) );
  faultLocationLay->addWidget( faultLocationRandomCheck );
  faultLocationRandomCheck->setChecked(false);
  connect(faultLocationRandomCheck, &QCheckBox::clicked,
          this, &AutoGenerateScenariosDialog::randomFaultLocationChecked);
  faultLocationForm = new QDoubleSpinBox(dialog);
  faultLocationLay->addWidget( faultLocationForm );
  faultLocationForm->setDecimals( 3 );
  faultLocationForm->setRange( 0.0, 1.0 );
  faultLocationForm->setValue( 0.5 );

  // Fault start
  auto* faultStartLay( new QHBoxLayout() );
  mainLay->addLayout( faultStartLay );
  auto* faultStartLabel( new QLabel("Fault Start [sec]", dialog) );
  faultStartLay->addWidget( faultStartLabel );
  auto* faultStartRandomCheck( new QCheckBox("Random", dialog) );
  faultStartLay->addWidget( faultStartRandomCheck );
  faultStartRandomCheck->setChecked(false);
  connect(faultStartRandomCheck, &QCheckBox::clicked,
          this, &AutoGenerateScenariosDialog::randomFaultStartChecked);
  faultStartForm = new QDoubleSpinBox(dialog);
  faultStartLay->addWidget( faultStartForm );
  faultStartForm->setDecimals( 3 );
  faultStartForm->setRange( 0.000,FAULTSTOP );
  faultStartForm->setValue( FAULTSTART );

  // Fault Stop
  auto* faultStopLay( new QHBoxLayout() );
  mainLay->addLayout( faultStopLay );
  auto* faultStopLabel( new QLabel("Fault Stop [sec]", dialog) );
  faultStopLay->addWidget( faultStopLabel );
  auto* faultStopRandomCheck( new QCheckBox("Random", dialog) );
  faultStopLay->addWidget( faultStopRandomCheck );
  faultStopRandomCheck->setChecked(false);
  connect(faultStopRandomCheck, &QCheckBox::clicked,
          this, &AutoGenerateScenariosDialog::randomFaultStopChecked);
  faultStopForm = new QDoubleSpinBox(dialog);
  faultStopLay->addWidget( faultStopForm );
  faultStopForm->setDecimals( 3 );
  faultStopForm->setRange( 0.001,4.000 );
  faultStopForm->setValue( FAULTSTOP );
  connect(faultStopForm, qOverload<double>(&QDoubleSpinBox::valueChanged),
          this, &AutoGenerateScenariosDialog::faultStopChanged);

  // Ok & Cancel buttons
  auto* buttonLay = new QHBoxLayout();
  mainLay->addLayout( buttonLay );
  auto* okb = new QPushButton("OK");
  buttonLay->addWidget( okb );
  dialog->connect(okb, &QPushButton::clicked, dialog, &QDialog::accept);
  auto* cancelb = new QPushButton("Cancel");
  buttonLay->addWidget( cancelb );
  dialog->connect(cancelb, &QPushButton::clicked, dialog, &QDialog::reject);

  // Execute dialog
  if ( dialog->exec() ){
    // Dialog executed properly
    _scenarioStopTime = sceStopForm->value();
    _trip = tripCheck->isChecked();
    _ignoreLowZBranches = lowZCheck->isChecked();
    if ( faultLocationRandomCheck->isChecked() )
      _faultLocation = -1;
    else
      _faultLocation = faultLocationForm->value();
    if ( faultStartRandomCheck->isChecked() )
      _faultStart = -1;
    else
      _faultStart = faultStartForm->value();
    if ( faultStopRandomCheck->isChecked() )
      _faultStop = -1;
    else
      _faultStop = faultStopForm->value();

    return 0;

  } else {
    // Dialog failed
    return 1;
  }
  return 0;
}

void AutoGenerateScenariosDialog::sceStopChanged(double val){
  if ( faultStopForm->value() > val )
    faultStopForm->setValue(val);
  faultStopForm->setMaximum( val );
  return;
}

void AutoGenerateScenariosDialog::faultStopChanged(double val){
  if ( faultStartForm->value() > val )
    faultStartForm->setValue(val);
  faultStartForm->setMaximum( val );
}

void AutoGenerateScenariosDialog::randomFaultLocationChecked(bool checked){
  faultLocationForm->setEnabled(!checked);
  return;
}

void AutoGenerateScenariosDialog::randomFaultStartChecked(bool checked){
  faultStartForm->setEnabled(!checked);
  return;
}

void AutoGenerateScenariosDialog::randomFaultStopChecked(bool checked){
  faultStopForm->setEnabled(!checked);
  return;
}
