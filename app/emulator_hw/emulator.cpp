
#include "emulator.h"

#include <array>
using namespace elabtsaot;

#include "powersystem.h"
#include "emulatorbranch.h"
#include "encoder.h"
#include "auxiliary.h"
#include "precisiontimer.h"
#include "ssutils.h"
#include "atom.h"
#include "branch.h"
#include "bus.h"
#include "emulatorhw.h"
#include "generator.h"
#include "load.h"
#include "node.h"
#include "potentiometer.h"
#include "pwsmappermodel.h"
#include "pwsmappermodelelement.h"
#include "pwsmodelelement.h"
#include "slicedigital.h"
#include "usbfpgainterface.h"

#include <boost/numeric/ublas/operation.hpp> // for axpy_prod

using std::string;
using std::wstring;
using std::vector;
using std::polar;
using std::map;
using std::pair;
#include <cmath>
#include <iostream>
using std::cout;
using std::endl;
#include <utility>
using std::make_pair;
#include <cmath>
#include <algorithm>
#include <boost/numeric/ublas/matrix.hpp>
#include <boost/numeric/ublas/vector.hpp>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

constexpr auto REAL_VOLTAGE_REF_MEASURED_VAL = 2.5;
constexpr auto IMAG_VOLTAGE_REF_MEASURED_VAL = 2.5;
constexpr auto DEVICE_CALIBRATION_SIGNATURE = 36864;
//#define DEVICE_PIPELINES_SIGNARTURE 39320

constexpr auto DEFAULT_RATIOZ = 20000;
constexpr auto DEFAULT_RATIOV = 1;
constexpr auto DEFAULT_MAXI_PU = 16;

constexpr auto DEFAULT_DCRATIOZ = 20000;
constexpr auto DEFAULT_DCRATIOV = 2;
constexpr auto DEFAULT_DCMAXI_PU = 16;
constexpr auto START_RESET_CHANGE_LOC = 334;

Emulator::Emulator(Powersystem const* pws) :
    _emuhw(new EmulatorHw()),
    _pws(pws),
    _mmd(new PwsMapperModel(_pws,_emuhw)),
    _usb(new USBFPGAInterface()),
    _ratioZ(DEFAULT_RATIOZ),
    _ratioV(DEFAULT_RATIOV),
    _ratioI(_ratioV/_ratioZ),
    _maxIpu(DEFAULT_MAXI_PU) {

  // Initialize voltage references precalibration measurements map
  // This map corresponds to (real, imag) tap settings required for emulator
  // board with name 'key', in order to get REAL_VOLTAGE_REF_MEASURED_VAL and
  // IMAG_VOLTAGE_REF_MEASURED_VAL at its output

  // std::string
  _vRefsPrecalibrationMap[ "Emulator 1" ] = make_pair( 32848, 32784 ); // old
  _vRefsPrecalibrationMap[ "Emulator 2" ] = make_pair( 32786, 32749 ); // old
  _vRefsPrecalibrationMap[ "Emulator 3" ] = make_pair( 32816, 32672 ); // old
  _vRefsPrecalibrationMap[ "Emulator 4" ] = make_pair( 32896, 32672 ); // old
  _vRefsPrecalibrationMap[ "Emulator 5" ] = make_pair( 32812, 32777 ); // new
  _vRefsPrecalibrationMap[ "Emulator 6" ] = make_pair( 32820, 32758 ); // new
  _vRefsPrecalibrationMap[ "Emulator 7" ] = make_pair( 32781, 32706 ); // new
  _vRefsPrecalibrationMap[ "Emulator 8" ] = make_pair( 32828, 32865 ); // new

  // std::wstring
  _vRefsPrecalibrationMapW[ L"Emulator 1" ] = make_pair( 32848, 32784 ); // old
  _vRefsPrecalibrationMapW[ L"Emulator 2" ] = make_pair( 32786, 32749 ); // old
  _vRefsPrecalibrationMapW[ L"Emulator 3" ] = make_pair( 32816, 32672 ); // old
  _vRefsPrecalibrationMapW[ L"Emulator 4" ] = make_pair( 32896, 32672 ); // old
  _vRefsPrecalibrationMapW[ L"Emulator 5" ] = make_pair( 32812, 32777 ); // new
  _vRefsPrecalibrationMapW[ L"Emulator 6" ] = make_pair( 32820, 32758 ); // new
  _vRefsPrecalibrationMapW[ L"Emulator 7" ] = make_pair( 32781, 32706 ); // new
  _vRefsPrecalibrationMapW[ L"Emulator 8" ] = make_pair( 32828, 32865 ); // new
}

Emulator::~Emulator(){
  delete _emuhw;
  delete _usb;
  delete _mmd;
}

int Emulator::init(EmulatorOpType opType, Powersystem const* pws ){

  // Regardless of the previous state init() resets the state of the Emulator
  // to the initial state
  _state = EMU_STATE_START;

  int ans = 0;
  if ( pws != nullptr && _pws != pws ){
    // A new powersystem has been supplied as argument to the Emulator
    _pws = pws;
    delete _mmd;
    _mmd = new PwsMapperModel( _pws, _emuhw );
  } else {
    // The powersystem pointer remains the same (or no arg has been provided)
    ans |= _mmd->init(); // also initializes _mmd
  }
  // Anyway reinitialize the usb connection
  ans |= _usb->init();

  // init private members
  switch (opType){
  case EMU_OPTYPE_GPF:
  case EMU_OPTYPE_TD:
    _ratioZ = static_cast<double>(DEFAULT_RATIOZ);
    _ratioV = static_cast<double>(DEFAULT_RATIOV);
    _ratioI = static_cast<double>(_ratioV/_ratioZ);
    _maxIpu = static_cast<double>(DEFAULT_MAXI_PU);
    break;
  case EMU_OPTYPE_DCPF:
    _ratioZ = static_cast<double>(DEFAULT_DCRATIOZ);
    _ratioV = static_cast<double>(DEFAULT_DCRATIOV);
    _ratioI = static_cast<double>(_ratioV/_ratioZ);
    _maxIpu = static_cast<double>(DEFAULT_DCMAXI_PU);
    break;
//  default:
//    ans |= 77;
//    break;
  }

  return ans;
}

int Emulator::set_pws( Powersystem const* pws ){

  // Calling set_pws() downsets the state of the Emulator to
  // EMU_STATE_SLCDEVASSIGNED
  if ( _state > EMU_STATE_SLCDEVASSIGNED )
    _state = EMU_STATE_SLCDEVASSIGNED;

  int ans = 0;
  if ( pws != nullptr && _pws != pws ){
    // A new powersystem has been supplied as argument to the Emulator
    _pws = pws;
    delete _mmd;
    _mmd = new PwsMapperModel( _pws, _emuhw );
  } else {
    // The powersystem pointer remains the same (or no arg has been provided)
    ans |= _mmd->init();
  }

  return ans;
}

void Emulator::hardResetPressed(){
  // Downset the state of the Emulator to EMU_STATE_SLCDEVASSIGNED
  if ( _state > EMU_STATE_SLCDEVASSIGNED )
    _state = EMU_STATE_SLCDEVASSIGNED;
  // Set the calibration state of the Emulator to EMU_CALSTATE_YES
  _state_calibration = EMU_CALSTATE_YES;
}

int Emulator::preconditionEmulator(EmulatorOpType opType){

  PrecisionTimer timer; // counts in seconds
  timer.Start();

  int ans = 0;
  // --------------- Map & fit & encode pws ---------------
  switch (_state){
  case EMU_STATE_START:
    ans = initializeUSB(); // would change _state to EMU_STATE_USBINIT
    if (ans) return 10;
    cout << "Emulator::_preconditionEmulator(): ";
    cout << "initialize usb " << timer.Stop() << " s" << endl;
    timer.Start();
    [[fallthrough]];
  case EMU_STATE_USBINIT:
    ans = autoAssignSlicesToDevices(); // would change _state to EMU_STATE_SLCDEVASSIGNED
    if (ans) return 11;
    cout << "Emulator::_preconditionEmulator(): ";
    cout << "auto assign slices to devices " << timer.Stop() << " s" << endl;
    timer.Start();
    [[fallthrough]];
  case EMU_STATE_SLCDEVASSIGNED:
    ans = autoMapping();
    if (ans) return 12;
    cout << "Emulator::_preconditionEmulator(): ";
    cout << "auto mapping " << timer.Stop() << " s" << endl;
    timer.Start();
    ans = validateMapping(); // would change _state to EMU_STATE_MAPOK
    if (ans) return 13;
    cout << "Emulator::_preconditionEmulator(): ";
    cout << "validate mapping " << timer.Stop() << " s" << endl;
    timer.Start();
    [[fallthrough]];

  case EMU_STATE_MAPOK:
    ans = autoFitting(opType);
    if (ans) return 14;
    cout << "Emulator::_preconditionEmulator(): ";
    cout << "auto fitting " << timer.Stop() << " s" << endl;
    timer.Start();
    ans = validateFitting(opType);
    if (ans) return 15;
    cout << "Emulator::_preconditionEmulator(): ";
    cout << "validate fitting " << timer.Stop() << " s" << endl;
    timer.Start();
    [[fallthrough]];
  case EMU_STATE_FITOK:
    ans = encodePowersystem(opType);
    if (ans) return 16; // would change _state to EMU_STATE_PWSENCODED
    cout << "Emulator::_preconditionEmulator(): ";
    cout << "encode powersystem " << timer.Stop() << " s" << endl;
    timer.Start();
  case EMU_STATE_PWSENCODED:
    // Emulator is ready to simulate
    break;
  default:
    return 17; // weird _state
  }

  // --------------- End calibration mode ---------------
  if ( _state_calibration == EMU_CALSTATE_YES ){
    cout << "Emulator::_preconditionEmulator(): ";
    cout << "end calibration mode " << timer.Stop() << " s" << endl;
    endCalibrationMode();
  }

  return 0;
}

int Emulator::setSliceCount(size_t val, EmulatorOpType opType){

  int ans(0);

//  // Regardless of the previous state setSliceCount() resets the state of the
//  // Emulator to the initial state
//  _state = EMU_STATE_START;
  // Downset the state of the Emulator to EMU_STATE_USBINIT
  if ( _state > EMU_STATE_USBINIT )
    _state = EMU_STATE_USBINIT;

  // init private members
  switch (opType){
  case EMU_OPTYPE_GPF:
  case EMU_OPTYPE_TD:
    _ratioZ = static_cast<double>(DEFAULT_RATIOZ);
    _ratioV = static_cast<double>(DEFAULT_RATIOV);
    _ratioI = static_cast<double>(_ratioV/_ratioZ);
    _maxIpu = static_cast<double>(DEFAULT_MAXI_PU);
    break;
  case EMU_OPTYPE_DCPF:
    _ratioZ = static_cast<double>(DEFAULT_DCRATIOZ);
    _ratioV = static_cast<double>(DEFAULT_DCRATIOV);
    _ratioI = static_cast<double>(_ratioV/_ratioZ);
    _maxIpu = static_cast<double>(DEFAULT_DCMAXI_PU);
    break;
//  default:
//    ans |= 77;
//    break;
  }

  // Update emulator
  ans = _emuhw->init(val);
  if (ans) return 1;

  // Initialize mmd
  ans = _mmd->init();
  if (ans) return 3;

  // Update _sliceDeviceMap
  _sliceDeviceMap.clear();
  for (size_t k=0; k!=val; ++k)
    _sliceDeviceMap.insert(pair<size_t,int>(k,-1));

  return 0;
}

int Emulator::reset(bool complete, EmulatorOpType opType){

  int ans(0);

  // init private members
  switch (opType){
  case EMU_OPTYPE_GPF:
  case EMU_OPTYPE_TD:
    _ratioZ = static_cast<double>(DEFAULT_RATIOZ);
    _ratioV = static_cast<double>(DEFAULT_RATIOV);
    _ratioI = static_cast<double>(_ratioV/_ratioZ);
    _maxIpu = static_cast<double>(DEFAULT_MAXI_PU);
    break;
  case EMU_OPTYPE_DCPF:
    _ratioZ = static_cast<double>(DEFAULT_DCRATIOZ);
    _ratioV = static_cast<double>(DEFAULT_DCRATIOV);
    _ratioI = static_cast<double>(_ratioV/_ratioZ);
    _maxIpu = static_cast<double>(DEFAULT_DCMAXI_PU);
    break;
//  default:
//    ans |= 77;
//    break;
  }

  // Reset emulator hardware
  ans = _emuhw->reset(complete);
  if (ans) return ans;

  // If a complete reset is asked for do not precalibrate slices
  if (!complete){
    // Precalibrate the slices according to premade measurements
    for (size_t k = 0; k != _emuhw->sliceSet.size(); ++k){
      _precalibrateSlice(k , true );
    }
  }

  return 0;
}

size_t Emulator::getHwSliceCount() const{ return _emuhw->sliceSet.size(); }

int Emulator::nodeSetGPF(size_t id_tab, size_t id_ver, size_t id_hor, Bus bus){
  int ans = 0;
  Slice* slc = &_emuhw->sliceSet[id_tab];

  bool const slack = (bus.type==BUSTYPE_SLACK);
  // Disconnect everything from the node
  ans |= slc->dig.remove(id_ver,id_hor);
  if (ans) return 21;
  slc->ana.nodeDisconnect(id_ver,id_hor);

  double const Vmaxreal = slc->ana.real_voltage_ref.out_max() - slc->ana.real_voltage_ref.out();
  double const Vmaximag = slc->ana.imag_voltage_ref.out_max()- slc->ana.imag_voltage_ref.out();
  // Normal PQ (non-slack) bus
  if (!slack){
    // Normal (non-slack) bus inserted into PQ pipeline
    ans = slc->dig.pipe_GPFPQ.insert_element(id_ver,id_hor,bus,true);
    if (ans) return 22;
    // Connect analog node as current source
    double const Vmax = std::min(Vmaxreal,Vmaximag);
    double const seriesR = Vmax/(_maxIpu*_ratioI);
    slc->ana.nodeCurrentSource(id_ver,id_hor, seriesR, -1); // result ignored: check below is disabled
//    if (ans) return 23;
  }

  // Slack bus
  else {
    // Adjust bus.P & .Q accordingly
    complex const V(polar(bus.V,bus.theta));
    double const imagI = _maxIpu *  V.real()*_ratioV / Vmaxreal;
    double const realI = _maxIpu *  V.imag()*_ratioV / Vmaximag;
    complex const I(realI,imagI);
    complex const S = V*conj(I);
    bus.P = S.real();
    bus.Q = S.imag();
    // Slack bus inserted into Slack pipeline
    ans = slc->dig.pipe_GPFslack.insert_element(id_ver,id_hor,bus,true);
    if (ans) return 31;
    // Connect analog node as voltage source
    ans = slc->ana.nodeVoltageSource(id_ver, id_hor, -1);
    if (ans) return 32;
  }
  return 0;
}

int Emulator::nodeSetDCPF(size_t id_tab, size_t id_ver, size_t id_hor, Bus const& bus){
  int ans = 0;
  Slice* slc = &_emuhw->sliceSet[id_tab];

  bool const slack = (bus.type==BUSTYPE_SLACK);
  // Disconnect everything from the node
  ans |= slc->dig.remove(id_ver,id_hor);
  if (ans) return 21;
  slc->ana.nodeDisconnect(id_ver,id_hor);

  // Normal (non-slack) bus
  if (!slack){
    /*      ____    I
     *  V -|____|--->--o NODE
     *       R
     *
     * V: Vdac-Vref (Vdac - 2.5)
     * R: series resistor; converting V to I
     * I: current into the node
     *
     * For max I we need max V:
     *  Vdac_max - Vref = I_max * R
     * Max I in pu is 16. So max physical I is 16*ratioI.
     *  Vdac_max - Vref = Ipu_max*ratioI * R
     *  R = (Vdac_max-Vref)/(Ipu_max*ratioI)
     * The latter value for R, respect limits for Vdac_max and Ipu_max */
    double const realVmax = NODE_DAC_MAXOUT-slc->ana.real_voltage_ref.out();
    double const seriesR = realVmax /(_maxIpu*_ratioI);
    slc->dig.injectionTypes.at(id_ver).at(id_hor) = NODE_IINJECTION;
    slc->dig.IInjections.at(id_ver).at(id_hor) = bus.P; // Ideally i would like to have bus.P*_ratioI here
                                                  // but Guillaume is expecting value in [pu]
    slc->ana.nodeCurrentSource(id_ver,id_hor, seriesR, -1); // result ignored: check below is disabled
//    if (ans) return 23;
  }

  // Slack bus
  else {
    slc->dig.injectionTypes.at(id_ver).at(id_hor) = NODE_VINJECTION;
    slc->dig.VInjections.at(id_ver).at(id_hor) = bus.theta*_ratioV;
    ans = slc->ana.nodeVoltageSource(id_ver, id_hor, -1);
    if (ans) return 32;
  }
  return 0;
}

int Emulator::nodeSetTD(size_t id_tab, size_t id_ver, size_t id_hor, Generator const& gen){
  Slice* slc = &_emuhw->sliceSet[id_tab];

  // Disconnect everything from the node
  slc->dig.remove(id_ver,id_hor);
  slc->ana.nodeDisconnect(id_ver,id_hor);

  double const Vmaxreal = slc->ana.real_voltage_ref.out_max()- slc->ana.real_voltage_ref.out();
  double const Vmaximag = slc->ana.imag_voltage_ref.out_max()- slc->ana.imag_voltage_ref.out();
  if ( gen.M < GEN_MECHSTARTTIME_THRESHOLD ){
    // Normal (non-slack) generator inserted into generator pipeline
    // Configure dig.pipe_gen
    if ( slc->dig.pipe_TDgen.insert_element(id_ver, id_hor, gen, true) )
      return 25;

    double const shuntR = gen.xd_1 * _ratioZ;
    double const seriesR = _seriesR(*slc);
    if ( slc->ana.nodeCurrentSource(id_ver,id_hor, seriesR, shuntR) )
      return 27;
  } else { // ( gen.M() >= GEN_MECHSTARTTIME_THRESHOLD )
    // Slack generator (for dynamic analysis) inserted into const I load
    // pipeline. Convert gen to const I load as needed so as to have the voltage
    // DAC (output of the const I pipeline) to output constant voltage to the
    // node (by closing the node::_real/imag_sw_voltage)
    // We need emulator hw voltage of = 1+j0 pu
    // On the emulator topology the real current is related to the imag voltage
    // and the imag current to the real voltage
    // Current corresponding to real( gen.Uss() ) has to be output to imag I and
    // current corresponding to imag( gen.Uss() ) has to be output to real I
    // V [pu]*ratioV > V [V] > DACcode = V/maxV > I [pu] = DACcode * maxI[pu]
    // e.g. for
    // ratioV = 2 Volt/pu, maxV = 2.5 (DAC range [-2.5,+2.5] V), maxI = 16 [pu]
    // for desired Voltage = 1 + j0 [u] -> 2 + j0 [V]
    // the resulting DAC code would be 2/maxV = 2/2.5 = 0.8
    // and the resulting currents = maxI(0*0.8 + j 1*0.8) = 0 + j12.8 pu
    double const imagI = _maxIpu *  gen.Vss.real()*_ratioV / Vmaxreal;
    double const realI = _maxIpu *  gen.Vss.imag()*_ratioV / Vmaximag;
    // So into the const I load pipeline we have to insert a fake "load" that
    // results in the above currents in [pu]
    complex const I ( realI, imagI );
    complex const S = gen.Vss * conj(I);
    Load temp_iload = Load();
    temp_iload.Pdemand = real(S);
    temp_iload.Qdemand = imag(S);
    temp_iload.setType(LOADTYPE_CONSTI);
    // Configure dig.pipe_iload
    if ( slc->dig.pipe_TDiload.insert_element(id_ver,id_hor,temp_iload,true) )
      return 26;
    // Notice: in ConstILoadPipeline::insert_element, temp_iload.pdemand/qdemand
    // are translated (again) to I = realI + j*imagI that was determined above.
    // That is the function is "fooled" with the "fake" load temp_iload :)

    // Slack is represented as a voltage source directly connected to the node
    if ( slc->ana.nodeVoltageSource(id_ver, id_hor, -1) )
      return 27;
  }
  return 0;
}

int Emulator::nodeSetTD(size_t id_tab, size_t id_ver, size_t id_hor, Load const& load){
  int ans = 0;
  Slice* slc = &_emuhw->sliceSet[id_tab];

  // Disconnect everything from the node
  ans |= slc->dig.remove(id_ver,id_hor);
  slc->ana.nodeDisconnect(id_ver,id_hor);

  if ( (load.Vexpa==2) && (load.Vexpb==2) ){
    // ------- Const Z load -------
    // Configure dig.pipe_zload
    if ( slc->dig.pipe_TDzload.insert_element(id_ver, id_hor, load, true) )
      return 24;

  } else if ( (load.Vexpa==1) && (load.Vexpb==0) ){
    // ------- Const P load -------
    // Configure dig.pipe_pload
    if ( slc->dig.pipe_TDpload.insert_element(id_ver, id_hor, load, true) )
      return 25;

  } else { // ( (load.Vexpa==1) && (load.Vexpb==1) )
    // ------- Const I load -------
    // ------- OR Unknown load type (assume const I load) -------
    // Configure dig.pipe_iload
    if ( slc->dig.pipe_TDiload.insert_element(id_ver, id_hor, load, true) )
      return 26;
  }

  // Configure atom as load
  ans |= slc->ana.nodeCurrentSource(id_ver,id_hor, _seriesR(*slc), -1);

  return ans;
}

/*! Maps a real world branch to an emulator branch
  from bus                    to bus
  |<------ x ------>|<- 1-x ->|
  |---------------------------|
  |                 |         |
                   ---
                    -  grounding  */
int Emulator::embrSet(size_t id_tab, size_t id_ver, size_t id_hor, size_t pos,
                       Branch const& br, double distanceOfGndFromNearEnd){
  Slice* slc = &_emuhw->sliceSet[id_tab];
  double const r_near = br.X * _ratioZ * distanceOfGndFromNearEnd;
  double const r_far  = br.X * _ratioZ * (1 - distanceOfGndFromNearEnd);
  if (br.status) return slc->ana.embrConnect(id_ver,id_hor,pos,r_near,r_far);
  else           return slc->ana.embrDisconnect(id_ver, id_hor, pos);
}

int Emulator::embrSetXtimesTap(size_t id_tab, size_t id_ver, size_t id_hor, size_t pos, Branch const& br){
  Slice* slc = &_emuhw->sliceSet[id_tab];
  double tap = br.Xratio;
  if (tap==0.) tap=1.; // assuming that (tap==0) => denotes line
  double const XtimesTap = br.X*tap;
  // The resistance is split evenly between the near and far ends
  // cppcheck-suppress duplicateAssignExpression
  double const r_near = XtimesTap*_ratioZ*0.5;
  double const r_far  = XtimesTap*_ratioZ*0.5;
  if (br.status) return slc->ana.embrConnect(id_ver,id_hor,pos,r_near,r_far);
  else           return slc->ana.embrDisconnect(id_ver, id_hor, pos);
}

int Emulator::initializeUSB(){

  // Regardless of the previous state, calling initializeUSB() resets the state
  // of the Emulator to the initial state
  _state = EMU_STATE_START;
  // Calling initializeUSB() also resets the calibration state of Emulator
  _state_calibration = EMU_CALSTATE_YES;

  int const ans = _usb->init();
  if (ans) return ans;

  // If the function executed properly, the state of Emulator changes
  // implementing the EMU_STATE_START -> EMU_STATE_USBINIT transition
  _state = EMU_STATE_USBINIT;
  return 0;
}

int Emulator::clearSliceDeviceMap(){

  // Calling clearSliceDeviceMap() downsets the state of the Emulator to
  // EMU_STATE_USBINIT
  if ( _state > EMU_STATE_USBINIT )
    _state = EMU_STATE_USBINIT;

  _sliceDeviceMap.clear();
  for ( size_t k = 0; k != _emuhw->sliceSet.size(); ++k )
    _sliceDeviceMap.insert( pair<size_t,int>(k,-1) );

  return 0;
}

int Emulator::assignSliceToDevice( size_t sliceId, int devId ){

  // Calling assignSliceToDevice() downsets the state of the Emulator to
  // EMU_STATE_USBINIT
  if ( _state > EMU_STATE_USBINIT )
    _state = EMU_STATE_USBINIT;

  // De-assign the selected device from the slice it was assigned to
  size_t oldSliceId = 0;
  bool deviceAssigned = false; // whether the device was assigned to another slice
  for (auto const& it : _sliceDeviceMap){
    if ( it.first == sliceId )
      // Skip if the device was assigned to the slice currently in question
      continue;

    if ( it.second == devId ){
      deviceAssigned = true;
      oldSliceId = it.first;
      break;
    }
  }
  if ( deviceAssigned ){
    _sliceDeviceMap.erase( oldSliceId );
    _sliceDeviceMap.insert( std::pair<size_t,int>( oldSliceId, -1 ) );
  }

  // Assign slice to the selected device
  _sliceDeviceMap.erase( sliceId );
  _sliceDeviceMap.insert( std::pair<size_t,int>( sliceId, devId ) );

  return 0;
}

// Automation function; calls initializeUSB(), clearSliceDeviceMap(),
// setSliceCount(), assignSliceToDevice(), validateSliceDeviceAssignement()
int Emulator::autoAssignSlicesToDevices(){

  // The default number of slices and default names for them
  constexpr size_t MAX_SLICE_COUNT = 4;
  std::array<string, MAX_SLICE_COUNT> const SLICE_NAMES_OLD = {
                                                    "Emulator 1",
                                                    "Emulator 2",
                                                    "Emulator 3",
                                                    "Emulator 4"
                                                  };
  std::array<string, MAX_SLICE_COUNT> const SLICE_NAMES_NEW = {
                                                    "Emulator 5",
                                                    "Emulator 6",
                                                    "Emulator 7",
                                                    "Emulator 8"
                                                  };
  std::array<wstring, MAX_SLICE_COUNT> const SLICE_PRODUCT_OLD = {
                                                    L"Emulator 1",
                                                    L"Emulator 2",
                                                    L"Emulator 3",
                                                    L"Emulator 4"
                                                     };
  std::array<wstring, MAX_SLICE_COUNT> const SLICE_PRODUCT_NEW = {
                                                    L"Emulator 5",
                                                    L"Emulator 6",
                                                    L"Emulator 7",
                                                    L"Emulator 8"
                                                     };

  // Initializes devices
  int ans = initializeUSB();
  if (ans) return 1;

  // Clear current assignment
  clearSliceDeviceMap();

  // Sets number of slices
  size_t const deviceCount = _usb->devices.size();
  if (deviceCount > 2*MAX_SLICE_COUNT)
    return 2;
  size_t const sliceCount = deviceCount;
  ans = setSliceCount(sliceCount,EMU_OPTYPE_TD);
  if (ans) return 3;

  // Assign slices to devices according to expected device names
  for (size_t k=0; k!=sliceCount; ++k){
    bool sliceAssigned = false;
    for (size_t m=0; m!=deviceCount; ++m){
      // First 4 slices
      if (k<MAX_SLICE_COUNT){
        // OLD names/product labels ("Emulator 1-4")
        if (    !_usb->devices[m].deviceName.compare( SLICE_NAMES_OLD.at(k) )
             || !_usb->devices[m].product.compare( SLICE_PRODUCT_OLD.at(k) ) ){
          // name or product label of device m matches the expected one (OLD)
          // for slice k
          assignSliceToDevice( k, static_cast<int>(m) );
          sliceAssigned = true;
          break;
        }

        // NEW names/product labels ("Emulator 5-8")
        if (    !_usb->devices[m].deviceName.compare( SLICE_NAMES_NEW.at(k) )
             || !_usb->devices[m].product.compare( SLICE_PRODUCT_NEW.at(k) ) ){
          // name or product label of device m matches the expected one (NEW)
          // for slice k
          assignSliceToDevice( k, static_cast<int>(m) );
          sliceAssigned = true;
          break;
        }
      }

      // Following 4 slices (can only be matched against NEW names/product labels)
      else if ( MAX_SLICE_COUNT <= k && k < 2*MAX_SLICE_COUNT ){
        if (    !_usb->devices[m].deviceName.compare( SLICE_NAMES_NEW.at(k-MAX_SLICE_COUNT) )
             || !_usb->devices[m].product.compare( SLICE_PRODUCT_NEW.at(k-MAX_SLICE_COUNT) ) ){
          // name or product label of device m matches the expected one (NEW)
          // for slice k
          assignSliceToDevice( k, static_cast<int>(m) );
          sliceAssigned = true;
          break;
        }
      }
    }

    // If the slice is still unassigned then auto-assignement has failed!
    if (!sliceAssigned) return 4;
  }

  // Validate assignment
  ans = validateSliceDeviceAssignement();
  if (ans) return 5;

  return 0;
}

int Emulator::validateSliceDeviceAssignement(){

  // Calling validateSliceDeviceAssignement() downsets the state of the
  // Emulator to EMU_STATE_USBINIT
  if ( _state > EMU_STATE_USBINIT )
    _state = EMU_STATE_USBINIT;
  // Else if the state of the Emulator is not at least EMU_STATE_USBINIT
  // the function is not executed (returns non-zero)
  else if ( _state < EMU_STATE_USBINIT )
    return -1;

  map<size_t,int>::iterator it;
  for ( size_t k  = 0 ; k != _emuhw->sliceSet.size() ; ++k ){
    it = _sliceDeviceMap.find(k);
    if ( it == _sliceDeviceMap.end() )
      // Slice k is unmapped
      return 1;
    if ( (*it).second < 0 || (*it).second >= static_cast<int>(_usb->devices.size()) )
      // Slice mapped to invalid device
      return 2;
  }

  // Precalibrate the slices according to premade measurements
  for (size_t k(0); k!=_emuhw->sliceSet.size(); ++k){
    _precalibrateSlice(k, true);
  }

  // If the function executed properly, the state of Emulator changes
  // implementing the EMU_STATE_USBINIT -> EMU_STATE_SLCDEVASSIGNED transtn.
  _state = EMU_STATE_SLCDEVASSIGNED;

  return 0;
}

int Emulator::usbWrite( size_t devId,
                        size_t starting_cypress_address,
                        vector<uint32_t> const& data ){
  return _usb->write( devId, starting_cypress_address, data );
}

int Emulator::usbRead( size_t devId,
                       size_t starting_cypress_address,
                       size_t words_to_read,
                       std::vector<uint32_t>& read_buffer ){
  return _usb->read( devId, starting_cypress_address, words_to_read, read_buffer );
}

int Emulator::endCalibrationMode(){

  // Regardless of the previous state init() resets the calibration state of the
  // Emulator to the initial state (YES: in calibration mode)
  _state_calibration = EMU_CALSTATE_YES;

  vector<bool> _isAtCalibrationMode_ = _isAtCalibrationMode();
  // Require all devices not to be at calibration mode
  bool calibrationModeChanged = false;
  for ( size_t k = 0 ; k != _usb->devices.size() ; ++k ){
    if ( _isAtCalibrationMode_[k] ){
      _endCalibrationMode( k );
      calibrationModeChanged = true;
    }
  }
  if ( calibrationModeChanged ){
    // Wait for mode change to be enacted
    auxiliary::sleep(500000);

    // Verify that change to the pipeline mode was successful
    _isAtCalibrationMode_ = _isAtCalibrationMode();
    for ( size_t k = 0 ; k != _usb->devices.size() ; ++k )
      if ( _isAtCalibrationMode_[k] != 0 )
        return 31;
  }

  // If the function executed properly, the calibration state of Emulator
  // changes implementing the EMU_CALSTATE_YES -> EMU_CALSTATE_NO transition
  _state_calibration = EMU_CALSTATE_NO;

  return 0;
}

void Emulator::set_ratioZ(double val){
  _ratioZ = val;
  _ratioI = _ratioV/_ratioZ;
}
void Emulator::set_ratioV(double val){
  _ratioV = val;
  _ratioI = _ratioV/_ratioZ;
}
void Emulator::set_maxIpu(double val){ _maxIpu = val; }

void Emulator::autoRatioZ(EmulatorOpType opType){
  double maxFlownetZ = NAN;
  switch (opType){
  case EMU_OPTYPE_GPF:
  case EMU_OPTYPE_TD:
    maxFlownetZ = _pws->getMaxX();
    break;
  case EMU_OPTYPE_DCPF:
    maxFlownetZ = _pws->getMaxXTimesTap();
    break;
//  default:
//    break;
  }
  double const maxEmulatorR = _emuhw->getMinMaxAchievableR();
  double const newRatioZ = maxEmulatorR/maxFlownetZ;
  set_ratioZ( newRatioZ );
}

double Emulator::getMaxR() const{ return _emuhw->getMinMaxAchievableR(); }

void Emulator::defaultRatios(EmulatorOpType opType){
  switch (opType){
  case EMU_OPTYPE_GPF:
  case EMU_OPTYPE_TD:
    _ratioZ = static_cast<double>(DEFAULT_RATIOZ);
    _ratioV = static_cast<double>(DEFAULT_RATIOV);
    _ratioI = static_cast<double>(_ratioV/_ratioZ);
    _maxIpu = static_cast<double>(DEFAULT_MAXI_PU);
    break;
  case EMU_OPTYPE_DCPF:
    _ratioZ = static_cast<double>(DEFAULT_DCRATIOZ);
    _ratioV = static_cast<double>(DEFAULT_DCRATIOV);
    _ratioI = static_cast<double>(_ratioV/_ratioZ);
    _maxIpu = static_cast<double>(DEFAULT_DCMAXI_PU);
    break;
//  default:
//    break;
  }
}

int Emulator::resetMapping(){
  // Calling resetMapping() downsets the state of the Emulator to EMU_STATE_SLCDEVASSIGNED
  if ( _state > EMU_STATE_SLCDEVASSIGNED )
    _state = EMU_STATE_SLCDEVASSIGNED;
  return _mmd->resetMapping();
}

void Emulator::cleaMappingHints(){ _mmd->clearHints(); }

void Emulator::hintComponent( int type, unsigned int extId){
  int const mdlId = _mmd->getElement_mdlId( type, extId );
  _mmd->hintComponent(type, mdlId);
}

int Emulator::mapComponent( int type, unsigned int extId,
                            int mapper_tab, int mapper_row, int mapper_col ){

  // Calling mapComponent() downsets the state of the Emulator to
  // EMU_STATE_SLCDEVASSIGNED
  if ( _state > EMU_STATE_SLCDEVASSIGNED )
    _state = EMU_STATE_SLCDEVASSIGNED;

  int const ans = _mmd->mapComponent( type, extId,
                                mapper_tab, mapper_row, mapper_col );
  if ( !ans )
    hintComponent( type, extId );
  return ans;
}

int Emulator::unmapComponent( int type, unsigned int extId){
  // Calling unmapComponent() downsets the state of the Emulator to EMU_STATE_SLCDEVASSIGNED
  if ( _state > EMU_STATE_SLCDEVASSIGNED )
    _state = EMU_STATE_SLCDEVASSIGNED;
  return _mmd->unmapComponent( type, extId );
}

int Emulator::autoMapping(){
  // Calling autoMapping() downsets the state of the Emulator to EMU_STATE_SLCDEVASSIGNED
  if ( _state > EMU_STATE_SLCDEVASSIGNED )
    _state = EMU_STATE_SLCDEVASSIGNED;
  return _mmd->autoMapping();
}

int Emulator::validateMapping(){
  // Calling validateMapping() downsets the state of the Emulator to
  // EMU_STATE_SLCDEVASSIGNED
  if ( _state > EMU_STATE_SLCDEVASSIGNED )
    _state = EMU_STATE_SLCDEVASSIGNED;
  // Else if the state of the Emulator is not at least
  // EMU_STATE_SLCDEVASSIGNED the function is not executed (returns non-zero)
  else if ( _state < EMU_STATE_SLCDEVASSIGNED )
    return -1;

  int const ans = _mmd->validate();
  if (ans) return ans;

  // If the function executed properly, the state of Emulator changes
  // implementing the EMU_STATE_SLCDEVASSIGNED -> EMU_STATE_MAPOK transition
  _state = EMU_STATE_MAPOK;

  return 0;
}

int Emulator::autoFitting(EmulatorOpType opType, vector<string>* outputMsg){
  // Calling autoFitting() downsets the state of the Emulator to EMU_STATE_MAPOK
  if (_state>EMU_STATE_MAPOK) _state = EMU_STATE_MAPOK;
  // Else if the state of the Emulator is not at least
  // EMU_STATE_MAPOK the function is not executed (returns non-zero)
  else if (_state<EMU_STATE_MAPOK) return -1;

  // ----- Fit branches -----
  int ans = _fitBranches(opType,outputMsg);
  if (ans) return ans;

  switch (opType){
  case EMU_OPTYPE_GPF:
    // ----- Fit buses -----
    ans = _fitBusesGPF(outputMsg);
    if (ans) return ans;
    break;
  case EMU_OPTYPE_DCPF:
    ans = _fitBusesDCPF(outputMsg);
    if (ans) return ans;
    break;
  case EMU_OPTYPE_TD:
    // ----- Fit generators -----
    ans = _fitGeneratorsTD(outputMsg);
    if (ans) return ans;
    // ----- Fit loads -----
    ans = _fitLoadsTD(outputMsg);
    if (ans) return ans;
    break;
  }

  return 0;
}

int Emulator::validateFitting(EmulatorOpType opType){
  // Calling validateFitting() downsets the state of the Emulator to
  // EMU_STATE_MAPOK
  if (_state>EMU_STATE_MAPOK)
    _state = EMU_STATE_MAPOK;
  // Else if the state of the Emulator is not at least
  // EMU_STATE_MAPOK the function is not executed (returns non-zero)
  else if (_state<EMU_STATE_MAPOK)
    return -1;


  vector<string> const errors = fittingErrors(opType);
  for (auto const& error : errors)
    cout << "Emulator::validateFitting(): " << error << endl;
  if (!errors.empty()) return 1;

  // If the function executed properly, the state of Emulator changes
  // implementing the EMU_STATE_MAPOK -> EMU_STATE_FITOK transition
  _state = EMU_STATE_FITOK;
  return 0;
}

namespace {

// Whether an emulator branch is connected and each of its two potentiometers
// can be set to r [Ohm]
constexpr bool isEmbrFitted(EmulatorBranch const& embr, double r){
  // A resistance too small for the potentiometers is a short circuit
  if (embr.sw_sc() && r <= POTENTIOMETER_RW) return true;
  return embr.pot_near_sw() && embr.pot_far_sw()
      && r > embr.pot_near_getRMin() && r < embr.pot_near_getRMax()
      && r > embr.pot_far_getRMin()  && r < embr.pot_far_getRMax();
}

} // end of anonymous namespace

vector<string> Emulator::fittingErrors(EmulatorOpType opType) const{
  vector<string> errors;
  auto check = [&errors](bool fitted, string const& type, unsigned int extId){
    if (!fitted)
      errors.push_back( type + " with ext id " + auxiliary::to_string(extId)
                        + " is not fitted, or needs a resistance out of range" );
  };

  for (size_t k=0; k!=_pws->getBranchCount(); ++k){
    Branch const* br = _pws->getBranch(k);
    check(_isBranchFitted(opType,*br), "Branch", br->extId);
  }
  if (opType == EMU_OPTYPE_TD){
    for (size_t k=0; k!=_pws->getGenCount(); ++k){
      Generator const* gen = _pws->getGenerator(k);
      check(_isGeneratorFitted(*gen), "Generator", gen->extId);
    }
    for (size_t k=0; k!=_pws->getLoadCount(); ++k){
      Load const* load = _pws->getLoad(k);
      check(_isLoadFitted(*load), "Load", load->extId);
    }
  } else {
    for (size_t k=0; k!=_pws->getBusCount(); ++k){
      Bus const* bus = _pws->getBus(k);
      check(_isBusFitted(opType,*bus), "Bus", bus->extId);
    }
  }
  return errors;
}

bool Emulator::_isBranchFitted(EmulatorOpType opType, Branch const& br) const{
  if (!br.status) return true;

  int tab = 0, row = 0, col = 0;
  size_t pos = 0;
  if (   _mmd->getElementMapping(PWSMODELELEMENTTYPE_BR, br.extId, &tab,&row,&col, &pos)
       || tab < 0)
    return false;
  Atom const* atom = _emuhw->sliceSet.at(tab).ana.getAtom(row,col);
  if (!atom->embr_exist[pos]) return false;

  // Resistance of each of the two potentiometers, as in embrSet() and
  // embrSetXtimesTap()
  double r = br.X*_ratioZ*0.5;
  if (opType == EMU_OPTYPE_DCPF && br.Xratio != 0.) r *= br.Xratio;

  return isEmbrFitted(atom->embr(pos,true), r) && isEmbrFitted(atom->embr(pos,false), r);
}

bool Emulator::_isBusFitted(EmulatorOpType opType, Bus const& bus) const{
  int tab = 0, row = 0, col = 0;
  if (   _mmd->getElementMapping(PWSMODELELEMENTTYPE_BUS, bus.extId, &tab,&row,&col, nullptr)
       || tab < 0)
    return false;
  SliceDigital const& dig = _emuhw->sliceSet.at(tab).dig;
  bool const slack = (bus.type==BUSTYPE_SLACK);
  if (opType == EMU_OPTYPE_DCPF)
    return dig.injectionTypes.at(row).at(col)
        == (slack ? NODE_VINJECTION : NODE_IINJECTION);
  return slack ? dig.pipe_GPFslack.search_element(row,col) >= 0
               : dig.pipe_GPFPQ.search_element(row,col) >= 0;
}

bool Emulator::_isGeneratorFitted(Generator const& gen) const{
  int tab = 0, row = 0, col = 0;
  if (   _mmd->getElementMapping(PWSMODELELEMENTTYPE_GEN, gen.extId, &tab,&row,&col, nullptr)
       || tab < 0)
    return false;
  Slice const& sl = _emuhw->sliceSet.at(tab);
  // A slack generator is in the constant current load pipeline
  if (gen.M >= GEN_MECHSTARTTIME_THRESHOLD)
    return sl.dig.pipe_TDiload.search_element(row,col) >= 0;
  Node const& node = sl.ana.getAtom(row,col)->node;
  return sl.dig.pipe_TDgen.search_element(row,col) >= 0
      && node.isCurrentRAchievable(_seriesR(sl))
      && node.isResistanceRAchievable(gen.xd_1*_ratioZ);
}

bool Emulator::_isLoadFitted(Load const& load) const{
  int tab = 0, row = 0, col = 0;
  if (   _mmd->getElementMapping(PWSMODELELEMENTTYPE_LOAD, load.extId, &tab,&row,&col, nullptr)
       || tab < 0)
    return false;
  Slice const& sl = _emuhw->sliceSet.at(tab);
  bool const inPipeline = sl.dig.pipe_TDzload.search_element(row,col) >= 0
                       || sl.dig.pipe_TDiload.search_element(row,col) >= 0
                       || sl.dig.pipe_TDpload.search_element(row,col) >= 0;
  return inPipeline
      && sl.ana.getAtom(row,col)->node.isCurrentRAchievable(_seriesR(sl));
}

double Emulator::_seriesR(Slice const& sl) const{
  double const Vmaxreal = sl.ana.real_voltage_ref.out_max() - sl.ana.real_voltage_ref.out();
  double const Vmaximag = sl.ana.imag_voltage_ref.out_max() - sl.ana.imag_voltage_ref.out();
  return std::min(Vmaxreal,Vmaximag)/(_maxIpu*_ratioI);
}

int Emulator::encodePowersystem(EmulatorOpType opType){

  // Calling autoFitting() downsets the state of the Emulator to
  // EMU_STATE_FITOK
  if ( _state > EMU_STATE_FITOK )
    _state = EMU_STATE_FITOK;
  // Else if the state of the Emulator is not at least
  // EMU_STATE_FITOK the function is not executed (returns non-zero)
  else if ( _state < EMU_STATE_FITOK )
    return -1;

  encoding.clear();
  encoding.resize( _emuhw->sliceSet.size() );

  for( size_t k = 0 ; k != _emuhw->sliceSet.size(); ++k ){
    switch (opType){
    case EMU_OPTYPE_GPF:
      encoder::encodeSliceGPF(_emuhw->sliceSet[k],encoding[k]); break;
    case EMU_OPTYPE_DCPF:
      encoder::encodeSliceDCPF(_emuhw->sliceSet[k],encoding[k]); break;
    case EMU_OPTYPE_TD:
      encoder::encodeSliceTD(_emuhw->sliceSet[k],encoding[k]); break;
    }
  }

  // If the function executed properly, the state of Emulator changes
  // implementing the EMU_STATE_FITOK -> EMU_STATE_PWSENCODED transition
  _state = EMU_STATE_PWSENCODED;

  return 0;
}

// Simply writes encoding to slices
int Emulator::writeEncoding(bool verify, bool force){

  PrecisionTimer timer; // counts in seconds
  timer.Start();

  // If the state of the Emulator is not at least EMU_STATE_PWSENCODED
  // then the function is not executed (returns non-zero)
  if (!force)
  if (_state<EMU_STATE_PWSENCODED)
    return -1;

  int ans = 0;
  for( size_t k = 0 ; k != _emuhw->sliceSet.size(); ++k ){
    // Limit checking
    int const devId = _sliceDeviceMap.at(k);
    if ( devId < 0 || devId >= static_cast<int>(_usb->devices.size()) )
      return 1;

    // Write bitstream to board
    ans = _usb->write(devId, 1, encoding[k]);
    if (ans) return 2;
    cout << "Emulator::_writeEncoding(): ";
    cout << "write dev" << devId << " " << timer.Stop() << " s" << endl;
    timer.Start();
  }

  // Verify encoding after writing was requested
  if ( verify ){
    ans = _verifyEncoding();
    if (ans) return 3;
    cout << "Emulator::_writeEncoding(): ";
    cout << "verify " << timer.Stop() << " s" << endl;
  }

  return 0;
}

EmulatorHw* Emulator::emuhw(){ return _emuhw; }
Powersystem const* Emulator::pws() const{ return _pws; }
PwsMapperModel* Emulator::mmd(){ return _mmd; }
vector<USBDevice> Emulator::getUSBDevices() const{ return _usb->devices; }
size_t Emulator::getUSBDevicesCount() const{ return _usb->devices.size(); }
double Emulator::ratioZ() const{ return _ratioZ; }
double Emulator::ratioV() const{ return _ratioV; }
double Emulator::ratioI() const{ return _ratioI; }
double Emulator::maxIpu() const{ return _maxIpu; }
map<size_t, int> Emulator::sliceDeviceMap() const{ return _sliceDeviceMap; }
int Emulator::sliceDeviceMap(size_t index) const{ return _sliceDeviceMap.at(index); }
int Emulator::state() const{ return _state; }
int Emulator::state_calibration() const{ return _state_calibration; }


int Emulator::_precalibrateSlice( size_t sliceId, bool toDefaultVoltage ){

  // Validate input argument
  if (sliceId>=_emuhw->sliceSet.size())
    return 1;

  // Validate slice mapping
  int const devId = _sliceDeviceMap.at( sliceId );
  if ( devId < 0 || devId >= static_cast<int>(_usb->devices.size()) )
    return 2;

  // Retrieve precalibration measurements for the device corresponding to the
  // slice in question
  Slice* sl = &_emuhw->sliceSet[sliceId];
  // by using the device name
  string const devName = _usb->devices[devId].deviceName;
  map<string, pair<unsigned int, unsigned int> >::const_iterator itName;
  itName = _vRefsPrecalibrationMap.find( devName );
  bool const foundName = (itName != _vRefsPrecalibrationMap.end());
  // by using the product label
  wstring const devProduct = _usb->devices[devId].product;
  map<wstring, pair<unsigned int, unsigned int> >::const_iterator itProduct;
  itProduct = _vRefsPrecalibrationMapW.find( devProduct );
  bool const foundProduct = (itProduct!= _vRefsPrecalibrationMapW.end());

  // Get the actual measurements
  pair<unsigned int, unsigned int> tapMeasurements;
  if ( foundName ){
    tapMeasurements = itName->second;
  } else if ( foundProduct ){
    tapMeasurements = itProduct->second;
  } else {
    // No measurement data for device with name devName
    return 3;
  }
  unsigned int const tapRealMeaserement = tapMeasurements.first;
  unsigned int const tapImagMeasurement = tapMeasurements.second;

  // Real voltage reference precalibration
  double newOutMax = sl->ana.real_voltage_ref.out_min()
      + (REAL_VOLTAGE_REF_MEASURED_VAL - sl->ana.real_voltage_ref.out_min())
      * ( (static_cast<double>(sl->ana.real_voltage_ref.tap_max()) + 1)
           / tapRealMeaserement );
  int ans = sl->ana.real_voltage_ref.set_out_max(newOutMax, true);
  if (ans) return 4;

  // Imag voltage reference precalibration
  newOutMax = sl->ana.imag_voltage_ref.out_min()
      + (IMAG_VOLTAGE_REF_MEASURED_VAL - sl->ana.imag_voltage_ref.out_min())
      * ( (static_cast<double>(sl->ana.imag_voltage_ref.tap_max()) + 1)
           / tapImagMeasurement );
  ans = sl->ana.imag_voltage_ref.set_out_max(newOutMax, true);
  if (ans) return 5;

  // Set voltage to default value if asked so
  if (toDefaultVoltage){
    ans = sl->ana.real_voltage_ref.set_out(REAL_VOLTAGE_REF_MEASURED_VAL);
    if (ans) return 6;
    ans = sl->ana.imag_voltage_ref.set_out(IMAG_VOLTAGE_REF_MEASURED_VAL);
    if (ans) return 7;
  }

  return 0;
}

vector<bool> Emulator::_isAtCalibrationMode() const{
  vector<bool> ans;
  vector<uint32_t> tempvector;
  for ( size_t k = 0 ; k != _usb->devices.size() ; ++k ){
    _usb->read(k, 0, 1, tempvector );
    if (tempvector[0] == DEVICE_CALIBRATION_SIGNATURE)
      ans.push_back( true );
    else
      ans.push_back( false );
  }
  return ans;
}

int Emulator::_endCalibrationMode(size_t devId){
  vector<uint32_t> tempvector;
  tempvector.push_back(5555);
  int const ans = _usb->write( devId, START_RESET_CHANGE_LOC , tempvector);
  if (ans) return 1;
  return 0;
}

int Emulator::_fitBranches(EmulatorOpType opType, vector<string>* outputMsg){
  size_t fit_embrpos = 0;
  size_t fit_tab = 0;     // tab where the component is to be fitted to
  size_t fit_row = 0;     // row where the component is to be fitted to
  size_t fit_col = 0;     // column where the component is to be fitted to
  for (size_t k=0; k!=_mmd->branchElements_size(); ++k){
    PwsMapperModelElement const* cdBr=_mmd->elementByIndex(PWSMODELELEMENTTYPE_BR,k);
    if (!cdBr->mapped )
      // Normally should never be reached!
      // Branch with ext id cdBr->extId is unmapped!
      return 40;

    // Determine fitting position
    bool const onTab = (cdBr->tab%2 == 0);
    bool const onRow = (cdBr->row%2 == 0);
    bool const onCol = (cdBr->col%2 == 0);
    size_t rows = 0, cols = 0;
    _emuhw->sliceSet[0].ana.size( rows, cols);

    if ( onTab & onRow & !onCol ){
      // Intratab - horizontal branch
      fit_tab = static_cast<size_t>(cdBr->tab)/2;
      fit_row = static_cast<size_t>(cdBr->row)/2;
      fit_col = (static_cast<size_t>(cdBr->col)-1)/2;
      fit_embrpos = EMBRPOS_R;

    } else if ( onTab & !onRow & onCol ){
      // Intratab - vertical branch
      fit_tab = static_cast<size_t>(cdBr->tab)/2;
      fit_row = (static_cast<size_t>(cdBr->row)-1)/2;
      fit_col = static_cast<size_t>(cdBr->col)/2;
      fit_embrpos = EMBRPOS_U;

    } else if ( onTab & !onRow & !onCol ){
      // Intratab - diagonal branch
      // Intratab diagonal branches can only be in the following sense:
      // bottom-left -> top-right
      fit_tab = static_cast<size_t>(cdBr->tab)/2;
      fit_row = (static_cast<size_t>(cdBr->row)-1)/2;
      fit_col = (static_cast<size_t>(cdBr->col)-1)/2;
      fit_embrpos = EMBRPOS_UR;

    } else if ( !onTab & onRow & onCol ){
      // Intertab branch - exactly vertical
      fit_tab = (static_cast<size_t>(cdBr->tab)-1)/2;
      fit_row = static_cast<size_t>(cdBr->row)/2;
      fit_col = static_cast<size_t>(cdBr->col)/2;
      if ( fit_row == (rows-1) ){
        // Top-row vertical intertab branches correspond to U embr pos
        fit_embrpos = EMBRPOS_U;
      } else if ( fit_col == (cols-1) ){
        // Last-column vertical intertab branches correspond to R embr pos
        fit_embrpos = EMBRPOS_R;
      } else if ( fit_col == 0 ){ // && fit_row != rows
        // First-column vertical intertab branches correspond to L embr pos
        fit_embrpos = EMBRPOS_L;
      } else if ( fit_row == 0 ){ // && fit_col != 0 && fit_col != cols
        // Bottom-row vertical intertab branches correspond to D embr pos
        fit_embrpos = EMBRPOS_D;
      } else {
        // Weird mapping!
        // Branch with ext id cdBr->extId mapped on invalid position:
        // [cdBr->tab,cdBr->row,cdBr->col] = [mapper_tab,row,col]
        return 41;
      }

    } else if ( !onTab & onRow & !onCol ){
      // Intertab branch - diagonal in the column sense
      // Corresponds to the diagonal intertab branches on the top of the
      // emulator grid
      fit_tab = (static_cast<size_t>(cdBr->tab)-1)/2;
      fit_row = static_cast<size_t>(cdBr->row)/2;
      fit_col = (static_cast<size_t>(cdBr->col)-1)/2;
      if ( fit_row == (rows-1) ){
        // Top-row diagonal (col. sense) intertab branches correspond to UR embr
        // pos
        fit_embrpos = EMBRPOS_UR;
      } else {
        // Weird mapping!
        // Branch with ext id cdBr->extId mapped on invalid position:
        // [cdBr->tab,cdBr->row,cdBr->col] = [mapper_tab,row,col]
        return 42;
      }

    } else if ( !onTab & !onRow & onCol ){
      // Intertab branch - diagonal in the row sense
      // Corresponds to the diagonal intertab branches on the right side of
      // the emulator grid
      fit_tab = (static_cast<size_t>(cdBr->tab)-1)/2;
      fit_row = (static_cast<size_t>(cdBr->row)-1)/2;
      fit_col = static_cast<size_t>(cdBr->col)/2;
      if ( fit_col == (cols-1) ){
        // Last-column diagonal (row sense) intertab branches correspond to UR
        // embr pos
        fit_embrpos = EMBRPOS_UR;
      } else {
        // Weird mapping!
        // Branch with ext id cdBr->extId mapped on invalid position:
        // [cdBr->tab,cdBr->row,cdBr->col] = [mapper_tab,row,col]
        return 43;
      }


    } else{ // ( !onTab & !onRow & !onCol )
      // Intertab branch
      // Warning! No such intertab branch is possible on the current version
      // of the emulator hardware! Nov 2011
      // Branch with ext id cdBr->extId mapped on invalid position:
      // [cdBr->tab,cdBr->row,cdBr->col] = [mapper_tab,row,col]
      return 44;
    }

    // Retrieve branch to be fitted
    Branch const* pBr = nullptr;
    int ans = _pws->getBranch( cdBr->extId, pBr );
    if (ans) return 45;

    // Fit
    switch (opType){
    case EMU_OPTYPE_DCPF:
      ans = embrSetXtimesTap(fit_tab, fit_row, fit_col, fit_embrpos, *pBr); break;
    case EMU_OPTYPE_GPF:
    case EMU_OPTYPE_TD:
      ans = embrSet(fit_tab, fit_row, fit_col, fit_embrpos, *pBr, 0.5); break;
    }

    if (ans){
      string const msg( "Fitting branch with ext id " + auxiliary::to_string(cdBr->extId)
                  + " failed with code " + auxiliary::to_string(ans) );
      if (outputMsg) outputMsg->push_back(msg);
    }
  }
  return 0;
}

int Emulator::_fitBusesGPF(vector<string>* outputMsg){
  for (size_t k=0; k!=_mmd->busElements_size(); ++k){
    PwsMapperModelElement const* cdBus = _mmd->elementByIndex(PWSMODELELEMENTTYPE_BUS,k);
    if (!cdBus->mapped) return 60;

    // Determine fitting position
    size_t const fit_tab = static_cast<size_t>(cdBus->tab) / 2;
    size_t const fit_row = static_cast<size_t>(cdBus->row) / 2;
    size_t const fit_col = static_cast<size_t>(cdBus->col) / 2;

    // Retrieve bus to be fitted
    Bus const* pBus = nullptr;
    int ans = _pws->getBus(cdBus->extId,pBus);
    if (ans) return 61;

    // Fit
    ans = nodeSetGPF(fit_tab,fit_row,fit_col, *pBus);
    if (ans){
      string const msg( "Fitting bus with ext id " + auxiliary::to_string(cdBus->extId)
                  + " failed with code " + auxiliary::to_string(ans) );
      if (outputMsg) outputMsg->push_back(msg);
    }
  }
  return 0;
}

int Emulator::_fitBusesDCPF(vector<string>* outputMsg){

  size_t const N(_pws->getBusCount());

  // Active power due to phase shifters
  ublas::vector<double> Pshift(N);
  size_t const Nbr(_pws->getBranchCount());
  ublas::vector<double> branchB(Nbr);
  ssutils::buildBranchB(*_pws,branchB);
  ublas::vector<double> Pshiftf(Nbr);
  for (size_t k(0); k!=Nbr; ++k){
    Branch const* branch = _pws->getBranch(k);
    Pshiftf(k) = -branchB(k)*branch->Xshift;
  }
  ublas::matrix<int,ublas::column_major> Cd(Nbr,N);
  ssutils::buildCd(*_pws,Cd);
  ublas::axpy_prod(trans(Cd),Pshiftf,Pshift,true); // updates Pshift

  std::vector<Bus> tempBus(N);     // local non-const bus storage
  ublas::vector<double> Pset(N);   // bus active power setpoint
  ublas::vector<double> Pshunt(N); // bus active power lost to shunt conductances
  ublas::vector<double> P(N);      // adjusted bus active power setpoint
  for (size_t k(0); k!=N; ++k){
    tempBus[k] = *_pws->getBus(k);  // instantiate local copy by
    // Reset voltage magnitudes to 1
    tempBus[k].V = 1.;
    // Active power injected to bus by gens and loads
    Pset(k) = tempBus[k].P;
    // Active power lost to shunt conductance
    Pshunt(k) = tempBus[k].Gsh;    // When V=(1.0+j0.0), Pshunt = Gsh
    // Adjust bus power injections for phase shifters and shunt conductances
    P(k) = Pset(k) - Pshift(k) - Pshunt(k);
    // Update bus power injection
    tempBus[k].P = P(k);
    tempBus[k].Q = 0.;              // we are interested only in active power injection
  }

  for (size_t k=0; k!=_mmd->busElements_size(); ++k){
    PwsMapperModelElement const* cdBus = _mmd->elementByIndex(PWSMODELELEMENTTYPE_BUS,k);
    if (!cdBus->mapped) return 60;

    // Determine fitting position
    size_t const fit_tab = static_cast<size_t>(cdBus->tab) / 2;
    size_t const fit_row = static_cast<size_t>(cdBus->row) / 2;
    size_t const fit_col = static_cast<size_t>(cdBus->col) / 2;

    // Retrieve intId of bus to be fitted
    int const busIntId = _pws->getBus_intId(cdBus->extId);
    if (busIntId<0) return 61;

    // Fit
    int const ans = nodeSetDCPF(fit_tab,fit_row,fit_col, tempBus[busIntId]);
    if (ans){
      string const msg( "Fitting but with ext id " + auxiliary::to_string(cdBus->extId)
                  + " failed with code " + auxiliary::to_string(ans) );
      if (outputMsg) outputMsg->push_back(msg);
    }
  }
  return 0;
}


int Emulator::_fitGeneratorsTD(vector<string>* outputMsg){
  for (size_t k=0 ; k!=_mmd->genElements_size() ; ++k){
    PwsMapperModelElement const* cdGen = _mmd->elementByIndex(PWSMODELELEMENTTYPE_GEN,k);
    // Normally should never be reached: Gen with ext id cdGen->extId is unmapped!
    if (!cdGen->mapped) return 50;

    // Determine fitting position
    size_t const fit_tab = static_cast<size_t>(cdGen->tab) / 2;
    size_t const fit_row = static_cast<size_t>(cdGen->row) / 2;
    size_t const fit_col = static_cast<size_t>(cdGen->col) / 2;

    // Retrieve generator to be fitted
    Generator const* pGen = nullptr;
    int ans = _pws->getGenerator( cdGen->extId, pGen );
    if (ans) return 51;

    // Fit
    ans = nodeSetTD(fit_tab,fit_row,fit_col, *pGen);
    if (ans){
      string const msg( "Fitting generator with ext id " + auxiliary::to_string(cdGen->extId)
                  + " failed with code " + auxiliary::to_string(ans) );
      if (outputMsg) outputMsg->push_back(msg);
    }
  }
  return 0;
}

int Emulator::_fitLoadsTD(vector<string>* outputMsg){
  for (size_t k=0; k!=_mmd->loadElements_size(); ++k){
    PwsMapperModelElement const* cdLoad = _mmd->elementByIndex( PWSMODELELEMENTTYPE_LOAD, k );
    // Normally should never be reached: Load with ext id cdLoad->extId is unmapped!
    if (!cdLoad->mapped) return 52;

    // Determine fitting position
    size_t const fit_tab = static_cast<size_t>(cdLoad->tab) / 2;
    size_t const fit_row = static_cast<size_t>(cdLoad->row) / 2;
    size_t const fit_col = static_cast<size_t>(cdLoad->col) / 2;

    // Retrieve load to be fitted
    Load const* pLoad = nullptr;
    int ans = _pws->getLoad( cdLoad->extId, pLoad );
    if (ans)
      // Load with ext id cdLoad->extId cannot be retrieved!
      return 53;

    // Fit
    ans = nodeSetTD(fit_tab,fit_row,fit_col, *pLoad);
    if (ans){
      string const msg( "Fitting load with ext id "
                  + auxiliary::to_string(cdLoad->extId)
                  + " failed with code " + auxiliary::to_string(ans) );
      if ( outputMsg )
        outputMsg->push_back(msg);
    }
  }
  return 0;
}

int Emulator::_verifyEncoding() const{

  vector<uint32_t> temp;

  for( size_t k = 0 ; k != _emuhw->sliceSet.size(); ++k ){
    // Limit checking
    int const devId = _sliceDeviceMap.at(k);
    if ( devId < 0 || devId >= static_cast<int>( _usb->devices.size()) )
      return -devId;

    // Verify data written
    int const ans = _usb->read( devId,  1 , encoding[k].size(), temp );
    if (ans)
      return static_cast<int>(k);
    if ( temp.size() != encoding[k].size() )
      return static_cast<int>(k+10);
    for ( size_t m = 0; m != temp.size(); ++m ){

      // Prevision for stop code 'hole' in encoding
      if ( m == 556 )
        continue;

      // Verify written conf against theoretically calculated one
      if ( temp[m] != encoding[k][m] )
        return static_cast<int>(k+100);
    }
  }

  return 0;
}
