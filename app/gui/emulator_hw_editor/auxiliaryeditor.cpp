
#include "auxiliaryeditor.h"
using namespace elabtsaot;

#include "auxiliary.h"
#include "encoder.h"
#include "emulator.h"
#include "tdemulator.h"
#include "moteurfengtian.h"
#include "importerexporter.h"

#include "logencodingdialog.h"
#include "rawreadfromdevicedialog.h"
#include "rawwritetodevicedialog.h"
#include "guiauxiliary.h"

#include <QFrame>
#include <QToolBar>
#include <QAction>
#include <QIcon>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QSpinBox>
#include <QPushButton>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include <QObject>
#include <QSplitter>
#include <QWidget>
#include <boost/numeric/ublas/matrix.hpp>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>

using std::cout;
using std::endl;
using std::vector;
using std::string;

AuxiliaryEditor::AuxiliaryEditor(Emulator* emu, TDEmulator* tde_hwe, MoteurFengtian* sse_fen, QWidget* parent) :
  QSplitter(Qt::Vertical, parent), _emu(emu), _tde_hwe(tde_hwe), _sse_fen(sse_fen) {

  // ---------------------------------------------------------------------------
  // ----- Global parameters group box -----
  auto* globalParamsBox = new QGroupBox("Global slice parameters", this);
  auto* globalParamsLay = new QFormLayout(globalParamsBox);
  globalParamsBox->setLayout( globalParamsLay );

  // RatioZ
  auto* ratioZLabel = new QLabel("RatioZ");
  ratioZForm = new QDoubleSpinBox();
  ratioZForm->setDecimals(0);
  ratioZForm->setSingleStep(1);
  ratioZForm->setRange(1., 100000.);
//  ratioZForm->setValue( _emu->ratioZ() );
  globalParamsLay->addRow( ratioZLabel, ratioZForm );

  // RatioV
  auto* ratioVLabel = new QLabel("RatioV");
  ratioVForm = new QDoubleSpinBox();
  ratioVForm->setDecimals(3);
  ratioVForm->setSingleStep(0.010);
  ratioVForm->setRange(0.100, 15.000);
//  ratioVForm->setValue( _emu->ratioV() );
  globalParamsLay->addRow( ratioVLabel, ratioVForm );

  // RatioI
  auto* ratioILabel = new QLabel("RatioI");
  ratioIForm = new QDoubleSpinBox();
  ratioIForm->setDecimals(6);
  ratioIForm->setSingleStep(0.000010);
//  ratioIForm->setValue( _emu->ratioI() );
  ratioIForm->setRange(0.000001,0.05);
  ratioIForm->setEnabled(false); // to prevent user editing this field
  globalParamsLay->addRow( ratioILabel, ratioIForm );

  // Maximum I [pu]
  auto* maxIpuLabel = new QLabel("Max I [pu]");
  maxIpuForm = new QDoubleSpinBox();
  //  ratioIForm->setDecimals(0);
  //  ratioIForm->setSingleStep(1);
//  maxIpuForm->setValue( _emu->maxIpu() );
  globalParamsLay->addRow( maxIpuLabel, maxIpuForm );

  // Update values
  _updtGlobals();

  // Auto ratioZ
  auto* autoRatioZLabel = new QLabel("Auto-scale RatioZ");
  auto* autoRatioZBut = new QPushButton("Auto-scale RatioZ");
  globalParamsLay->addRow(autoRatioZLabel, autoRatioZBut);

  // Default ratios
  auto* defaultRatiosTDLabel = new QLabel("Default Ratios (TD)");
  auto* defaultRatiosTDBut = new QPushButton("Default Ratios (TD)");
  globalParamsLay->addRow(defaultRatiosTDLabel, defaultRatiosTDBut);

  auto* defaultRatiosDCPFLabel = new QLabel("Default Ratios (DCPF)");
  auto* defaultRatiosDCPFBut = new QPushButton("Default Ratios (DCPF)");
  globalParamsLay->addRow(defaultRatiosDCPFLabel, defaultRatiosDCPFBut);

  auto* getMaxRLabel = new QLabel("Get max R");
  auto* getMaxRBut = new QPushButton("Get max R");
  globalParamsLay->addRow(getMaxRLabel, getMaxRBut);

  auto* buildGSlicesLabel = new QLabel("Build G slices");
  auto* buildGSlicesBut= new QPushButton("Build G slices");
  globalParamsLay->addRow(buildGSlicesLabel,buildGSlicesBut);

  // ----------------- Connect signals -----------------
  connect(ratioZForm, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &AuxiliaryEditor::ratioZSlot);
  connect(ratioVForm, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &AuxiliaryEditor::ratioVSlot);
  connect(maxIpuForm, qOverload<double>(&QDoubleSpinBox::valueChanged), this, &AuxiliaryEditor::maxIpuSlot);
  connect(autoRatioZBut, &QPushButton::clicked, this, &AuxiliaryEditor::autoRatioZTDSlot);
  connect(defaultRatiosTDBut, &QPushButton::clicked, this, &AuxiliaryEditor::defaultRatiosTDSlot);
  connect(defaultRatiosDCPFBut, &QPushButton::clicked, this, &AuxiliaryEditor::defaultRatiosDCPFSlot);
  connect(getMaxRBut, &QPushButton::clicked, this, &AuxiliaryEditor::getMinMaxResistorSlot);
  connect(buildGSlicesBut, &QPushButton::clicked, this, &AuxiliaryEditor::buildGSlicesSlot);

  // ---------------------------------------------------------------------------
  // ----- Raw usb operations group box -----
  auto* rawUsbBox = new QGroupBox("Raw USB operations", this);
  auto* rawUsbLay = new QFormLayout(rawUsbBox);
  rawUsbBox->setLayout(rawUsbLay);

  // Explicit raw read from device
  auto* rawReadLabel = new QLabel("Raw read from device");
  auto* rawReadBut = new QPushButton("Raw read from device");
  rawUsbLay->addRow(rawReadLabel,rawReadBut);

  // Explicit raw write to device
  auto* rawWriteLabel = new QLabel("Raw write from device");
  auto* rawWriteBut = new QPushButton("Raw write from device");
  rawUsbLay->addRow(rawWriteLabel,rawWriteBut);

  // ----------------- Connect signals -----------------
  connect(rawReadBut, &QPushButton::clicked, this, &AuxiliaryEditor::rawReadFromDeviceSlot);
  connect(rawWriteBut, &QPushButton::clicked, this, &AuxiliaryEditor::rawWriteToDeviceSlot);


  // ---------------------------------------------------------------------------
  // ----- Encoding operations group box -----
  auto* encodingBox = new QGroupBox("Encoding operations", this);
  auto* encodingLay = new QFormLayout(encodingBox);
  encodingBox->setLayout(encodingLay);

  // Encode (GPF) powersystem
  auto* encodePowersystemGPFLabel = new QLabel("Encode powersystem (GPF)");
  auto* encodePowersystemGPFBut = new QPushButton("Encode powersystem (GPF)");
  encodingLay->addRow(encodePowersystemGPFLabel,encodePowersystemGPFBut);

  // Encode (DCPF) powersystem
  auto* encodePowersystemDCPFLabel = new QLabel("Encode powersystem (DCPF)");
  auto* encodePowersystemDCPFBut = new QPushButton("Encode powersystem (DCPF)");
  encodingLay->addRow(encodePowersystemDCPFLabel,encodePowersystemDCPFBut);

  // Encode (TD) powersystem
  auto* encodePowersystemTDLabel = new QLabel("Encode powersystem (TD)");
  auto* encodePowersystemTDBut = new QPushButton("Encode powersystem (TD)");
  encodingLay->addRow(encodePowersystemTDLabel,encodePowersystemTDBut);

  // Write encoding
  auto* writeEncodingLabel = new QLabel("Write encoding");
  auto* writeEncodingBut = new QPushButton("Write encoding");
  encodingLay->addRow(writeEncodingLabel,writeEncodingBut);

  // Log Emulator::_encoding
  auto* logEncodingLabel = new QLabel("Log powersystem encoding");
  auto* logEncodingBut = new QPushButton("Log powersystem encoding");
  encodingLay->addRow(logEncodingLabel,logEncodingBut);

  // Import encoding
  auto* importEncodingLabel = new QLabel("Import encoding");
  auto* importEncodingBut = new QPushButton("Import encoding");
  encodingLay->addRow(importEncodingLabel,importEncodingBut);

  // ----------------- Connect signals -----------------
  connect(encodePowersystemGPFBut, &QPushButton::clicked, this, &AuxiliaryEditor::encodePowersystemGPFSlot);
  connect(encodePowersystemDCPFBut, &QPushButton::clicked, this, &AuxiliaryEditor::encodePowersystemDCPFSlot);
  connect(encodePowersystemTDBut, &QPushButton::clicked, this, &AuxiliaryEditor::encodePowersystemTDSlot);
  connect(writeEncodingBut, &QPushButton::clicked, this, &AuxiliaryEditor::writeEncodingSlot);
  connect(logEncodingBut, &QPushButton::clicked, this, &AuxiliaryEditor::logPowersystemEncodingSlot);
  connect(importEncodingBut, &QPushButton::clicked, this, &AuxiliaryEditor::importEncodingSlot);

  // ---------------------------------------------------------------------------
  // ----- GPF group box -----
  auto* gpfBox = new QGroupBox("MoteurFengtian operations", this);
  auto* gpfLay = new QFormLayout(gpfBox);
  gpfBox->setLayout(gpfLay);

  // Reset GPF
  auto* resetGPFLabel = new QLabel("Reset GPF");
  auto* resetGPFBut = new QPushButton("Reset GPF");
  gpfLay->addRow(resetGPFLabel,resetGPFBut);

  // ----------------- Connect signals -----------------
  connect(resetGPFBut, &QPushButton::clicked, this, &AuxiliaryEditor::resetGPFSlot);

  // ---------------------------------------------------------------------------
  // ----- Toolbar -----
  auto* auxiliaryEditorToolbar = new QToolBar("Emulator raw toolbar", this);
  this->addWidget( auxiliaryEditorToolbar );
  auxiliaryEditorToolbar->setFixedHeight(30);
  auxiliaryEditorToolbar->setToolTip("Please use with extreme caution!");

  // Hard-reset pressed button
  auto* hardResetPressedAct = new QAction( QIcon(":/images/reset_red.png"),
                                              "Hard reset pressed",
                                              auxiliaryEditorToolbar );
  auxiliaryEditorToolbar->addAction( hardResetPressedAct );
  connect(hardResetPressedAct, &QAction::triggered,
          this, &AuxiliaryEditor::hardResetPressedSlot);

  // End calibration mode button
  auto* endCalibrationAct = new QAction( QIcon(":/images/event.png"),
                                            "End calibration mode",
                                            auxiliaryEditorToolbar );
  auxiliaryEditorToolbar->addAction( endCalibrationAct );
  connect(endCalibrationAct, &QAction::triggered,
          this, &AuxiliaryEditor::endCalibrationSlot);

  // Reset emulation
  auto* resetEmulationAct = new QAction( QIcon(":/images/event.png"),
                                            "Reset emulation",
                                            auxiliaryEditorToolbar );
  auxiliaryEditorToolbar->addAction( resetEmulationAct );
  connect(resetEmulationAct, &QAction::triggered,
          this, &AuxiliaryEditor::resetEmulationSlot);

  // Validate slice device assignment
  auto* validateSliceAssignementAct = new QAction( QIcon(":/images/event.png"),
                                          "Validate slice device assignment",
                                          auxiliaryEditorToolbar );
  auxiliaryEditorToolbar->addAction( validateSliceAssignementAct );
  connect(validateSliceAssignementAct, &QAction::triggered,
          this, &AuxiliaryEditor::validateSliceAssignementSlot);

  // Validate mapping
  auto* validateMappingAct = new QAction( QIcon(":/images/event.png"),
                                             "Validate mapping",
                                             auxiliaryEditorToolbar );
  auxiliaryEditorToolbar->addAction( validateMappingAct );
  connect(validateMappingAct, &QAction::triggered,
          this, &AuxiliaryEditor::validateMappingSlot);

  // Validate fitting (PF)
  auto* validateFittingPFAct = new QAction(QIcon(":/images/event.png"),
                                              "Validate fitting",
                                              auxiliaryEditorToolbar);
  auxiliaryEditorToolbar->addAction(validateFittingPFAct);
  connect(validateFittingPFAct, &QAction::triggered, this, &AuxiliaryEditor::validateFittingPFSlot);

  // Validate fitting (TD)
  auto* validateFittingTDAct = new QAction(QIcon(":/images/event.png"),
                                              "Validate fitting",
                                              auxiliaryEditorToolbar);
  auxiliaryEditorToolbar->addAction(validateFittingTDAct);
  connect(validateFittingTDAct, &QAction::triggered, this, &AuxiliaryEditor::validateFittingTDSlot);

  auxiliaryEditorToolbar->addSeparator(); // -----

  // Get Emulator state
  auto* getEmulatorHwStateAct = new QAction( QIcon(":/images/event.png"),
                                                "Get Emulator state",
                                                auxiliaryEditorToolbar);
  auxiliaryEditorToolbar->addAction( getEmulatorHwStateAct );
  connect(getEmulatorHwStateAct, &QAction::triggered,
          this, &AuxiliaryEditor::getEmulatorHwStateSlot);

  // Get Emulator calibration state
  auto* getEmulatorHwCalStateAct = new QAction( QIcon(":/images/event.png"),
                                          "Get Emulator calibration state",
                                          auxiliaryEditorToolbar);
  auxiliaryEditorToolbar->addAction( getEmulatorHwCalStateAct );
  connect(getEmulatorHwCalStateAct, &QAction::triggered,
          this, &AuxiliaryEditor::getEmulatorHwCalStateSlot);
}


void AuxiliaryEditor::ratioZSlot(double val){
  _emu->set_ratioZ(val);
  ratioIForm->setValue(_emu->ratioI());
}
void AuxiliaryEditor::ratioVSlot(double val){
  _emu->set_ratioV(val);
  ratioIForm->setValue(_emu->ratioI());
}
void AuxiliaryEditor::maxIpuSlot(double val){
  _emu->set_maxIpu(val);
  ratioIForm->setValue(_emu->ratioI());
}
void AuxiliaryEditor::autoRatioZTDSlot(){
  _emu->autoRatioZ(EMU_OPTYPE_TD);
  _updtGlobals();
}
void AuxiliaryEditor::defaultRatiosTDSlot(){
  _emu->defaultRatios(EMU_OPTYPE_TD);
  _updtGlobals();
}
void AuxiliaryEditor::defaultRatiosDCPFSlot(){
  _emu->defaultRatios(EMU_OPTYPE_DCPF);
  _updtGlobals();
}

void AuxiliaryEditor::getMinMaxResistorSlot() const{
  cout << "Maximum achievable R: " << _emu->getMaxR() << endl;
}

void AuxiliaryEditor::buildGSlicesSlot() const{
  size_t const sliceCount = _emu->getHwSliceCount();
  ublas::matrix<double,ublas::column_major> G; // temp container
  for (size_t k(0); k!=sliceCount; ++k)
    _emu->emuhw()->sliceSet[k].ana.buildG(G,true); // debug-prints results
}

void AuxiliaryEditor::rawReadFromDeviceSlot(){

  size_t devId = 0, wordCount = 0;
  unsigned int startAddress = 0;
  int target = 0;
  string mode, fname;
  RawReadFromDeviceDialog dialog( _emu->getUSBDevicesCount(),
                                  devId, startAddress, wordCount,
                                  target, mode, fname,
                                  this );
  int ans = dialog.exec();
  if ( ans ) return;

  vector<uint32_t> rddata;
  ans = _emu->usbRead( devId, startAddress, wordCount, rddata );
  if ( ans ){
    cout << "Reading device " << devId << ": "
         << wordCount << " words starting at address " << startAddress
         << " failed with code " << ans << endl;
    return;
  }
  cout << "Reading device " << devId << ": "
       << wordCount << " words starting at address " << startAddress
       << " was successful!" << endl;
//  for ( size_t k = 0; k != rddata.size(); ++k )
//    cout<<"dev "<<devId<<"$  data["<<k+startAddress<<"]: "<< rddata[k]<<endl;

  switch ( target ){
  case RawReadFromDeviceDialogTarget_toConsole:
    auxiliary::log_vector( rddata, static_cast<int>(startAddress), mode, cout );
    break;
  case RawReadFromDeviceDialogTarget_toFile:
    auxiliary::log_vector( rddata, static_cast<int>(startAddress), mode, fname );
  default:
    // Do nothing!
    break;
  }


  return;
}

void AuxiliaryEditor::rawWriteToDeviceSlot(){

  size_t devId = 0;
  unsigned int startAddress = 0;
  vector<uint32_t> wrdata;
  RawWriteToDeviceDialog dialog( _emu->getUSBDevicesCount(),
                                 devId, startAddress, wrdata );
  int ans = dialog.exec();
  if ( ans ) return;

  ans = _emu->usbWrite( devId, startAddress, wrdata );
  if ( ans )
    cout << "Writing to device " << devId
         << ": " << wrdata.size()
         << " words starting at address " << startAddress
         << " failed with code " << ans << endl;
  else
    cout << "Writing to device " << devId
         << ": " << wrdata.size()
         << " words starting at address " << startAddress
         << " was successful!" << endl;

  return;
}

void AuxiliaryEditor::encodePowersystemGPFSlot(){
  int const ans = _emu->encodePowersystem(EMU_OPTYPE_GPF);
  if ( ans ) cout << "Encode (GPF) powersyetem failed with code " << ans << endl;
  else cout << "Encode powersyetem (GPF) was successful!" << endl;
  return;
}

void AuxiliaryEditor::encodePowersystemDCPFSlot(){
  int const ans = _emu->encodePowersystem(EMU_OPTYPE_DCPF);
  if ( ans ) cout << "Encode (DCPF) powersyetem failed with code " << ans << endl;
  else cout << "Encode powersyetem (DCPF) was successful!" << endl;
  return;
}

void AuxiliaryEditor::encodePowersystemTDSlot(){
  int const ans = _emu->encodePowersystem(EMU_OPTYPE_TD);
  if ( ans ) cout << "Encode (TD) powersyetem failed with code " << ans << endl;
  else cout << "Encode powersyetem (TD) was successful!" << endl;
  return;
}

void AuxiliaryEditor::writeEncodingSlot(){
  int const ans = _emu->writeEncoding(false,true);
  if ( ans ) cout << "Write encoding failed with code " << ans << endl;
  else cout << "Write encoding was successful!" << endl;
  return;
}

void AuxiliaryEditor::logPowersystemEncodingSlot(){
  // Get slice count, abort if zero
  size_t const sliceCount = _emu->getHwSliceCount();
  if (sliceCount==0) return;
  // Show options dialog
  size_t sliceId = 0;
  int target = 0;
  string mode, fname;
  LogEncodingDialog dialog( sliceCount, sliceId, target, mode, fname);
  int const ans = dialog.exec();
  if (ans) return;
  // Log according to options
  if (sliceId>=_emu->encoding.size())
    cout << "No encoding for sliceId: " << sliceId << endl;
  else
  switch ( target ){
  case LogEncodingDialogTarget_toConsole:
    auxiliary::log_vector( _emu->encoding.at(sliceId), 1, mode, cout );
    break;
  case LogEncodingDialogTarget_toFile:
    auxiliary::log_vector( _emu->encoding.at(sliceId), 1, mode, fname );
    break;
  default:
    break;
  }
}

void AuxiliaryEditor::importEncodingSlot(){
  int sliceId(-1);
//  int ans = guiauxiliary::askInt("Select slice",sliceId,-1,_emu->encoding.size()-1);
  int ans = guiauxiliary::askInt("Select slice",sliceId,-1,static_cast<int>(_emu->getHwSliceCount()-1));
  if (ans || sliceId<0) return;
  QString const filename = guiauxiliary::askFileName(QString("tep"),true);
  ans = io::importEncoding(filename.toStdString(), sliceId , *_emu, true);
  if (ans) cout << "Import encoding failed with code " << ans << endl;
  else cout << "Successfully imported encoding!" << endl;
}

void AuxiliaryEditor::hardResetPressedSlot(){
  _emu->hardResetPressed();
  cout << "Emulator structure notified for hard reset key press!" << endl;
}

void AuxiliaryEditor::endCalibrationSlot(){
  int const ans = _emu->endCalibrationMode();
  if ( ans ) cout << "Ending calibration mode failed with code " << ans << endl;
  else cout << "Successfully ended calibration mode!" << endl;
}

void AuxiliaryEditor::resetEmulationSlot(){
  int const ans = _tde_hwe->resetEmulation(true);
  if ( ans ) cout << "Reset emulation failed with code " << ans << endl;
  else cout << "Successfully reset the emulation!" << endl;
}

void AuxiliaryEditor::validateSliceAssignementSlot(){
  int const ans = _emu->validateSliceDeviceAssignement();
  if ( ans ) cout << "Slice-device assignment validation failed with code " <<ans<<endl;
  else cout << "Slice-device assignment validation was successful!" << endl;
}

void AuxiliaryEditor::validateMappingSlot(){
  int const ans = _emu->validateMapping();
  if ( ans ) cout << "Mapping validation failed with code " << ans << endl;
  else cout << "Mapping validation was successful!" << endl;
}

void AuxiliaryEditor::validateFittingPFSlot(){
  int const ans = _emu->validateFitting(EMU_OPTYPE_GPF);
  if ( ans ) cout << "Validate fitting (PF) failed with code " << ans << endl;
  else cout << "Validate fitting was successful!" << endl;
}

void AuxiliaryEditor::validateFittingTDSlot(){
  int const ans = _emu->validateFitting(EMU_OPTYPE_TD);
  if ( ans ) cout << "Validate fitting (TD) failed with code " << ans << endl;
  else cout << "Validate fitting was successful!" << endl;
}

void AuxiliaryEditor::getEmulatorHwStateSlot(){
  cout << "Emulator state: " << _emu->state() << endl;
}

void AuxiliaryEditor::getEmulatorHwCalStateSlot(){
  cout << "Emulator calibration state: " << _emu->state_calibration()<<endl;
}


void AuxiliaryEditor::resetGPFSlot(){
  int const ans = _sse_fen->resetGPF();
  if (ans) cout << "Reset GPF failed with code " << ans << endl;
  else cout << "Successfully reset GPF!" << endl;
}

void AuxiliaryEditor::_updtGlobals(){
  ratioZForm->setValue( _emu->ratioZ() );
  ratioVForm->setValue( _emu->ratioV() );
//  ratioIForm->setValue( _emu->ratioI() );
  maxIpuForm->setValue( _emu->maxIpu() );
}
