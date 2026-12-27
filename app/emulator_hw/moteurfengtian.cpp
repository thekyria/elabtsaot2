
#include "moteurfengtian.h"
using namespace elabtsaot;


#include "emulator.h"
#include "encoder.h"
#include "precisiontimer.h"
#include "auxiliary.h"
#include "bus.h"
#include "gpfpqpipeline.h"
#include "powersystem.h"
#include "property_t.h"
#include "pwsmappermodel.h"
#include "pwsmodelelement.h"
#include "slicedigital.h"
#include "ssengine.h"


#include <cmath>
#include <iostream>
using std::cout;
using std::endl;
using std::vector;
using std::polar;
#include <limits>
#include <boost/any.hpp>
#include <boost/numeric/ublas/vector.hpp>
#include <complex>
#include <cstddef>
#include <cstdint>
using std::numeric_limits;

enum MoteurFengtianProperties{
  MFT_PROPERTY_FLATSTART,
  MFT_PROPERTY_BETA1,
  MFT_PROPERTY_BETA2,
  MFT_PROPERTY_PTOL,
  MFT_PROPERTY_QTOL,
  MFT_PROPERTY_MAXIT,
  MFT_PROPERTY_METHOD,
  MFT_PROPERTY_TRIGD
};

enum MoteurFengtianMethod{
  MFT_METHOD_GPF = 0, // Guillaume Power Flow
  MFT_METHOD_DC = 1
};

constexpr auto GPF_ADDR_BETA = 604;
constexpr auto GPF_ADDR_START = 605;
constexpr auto GPF_ADDR_STOP = 606;
constexpr auto GPF_ADDR_MAXITER = 607;
[[maybe_unused]] constexpr auto GPF_ADDR_NIOSSAMPLE = 608;
constexpr auto GPF_ADDR_TOL = 609;
constexpr auto GPF_ADDR_ITERCOUNT = 610;
constexpr auto GPF_ADDR_RESULTS = 611;

constexpr auto GPF_WRCODE_START = 1111;
constexpr auto GPF_WRCODE_RESET = 2222;
constexpr auto GPF_WRCODE_HIZ = 6666;

constexpr auto GPF_RDCODE_CONVERGED = 9999;
constexpr auto GPF_RDCODE_NOTCONVERGED = 6666;
[[maybe_unused]] constexpr auto GPF_RDCODE_ISRESET = 3333;

// ---------------------------------

constexpr auto DCPF_ADDR_START = 605;
constexpr auto DCPF_ADDR_RESULTS = 611;

constexpr auto DCPF_WRCODE_START = 1111;
constexpr auto DCPF_WRCODE_HIZ = 6666;

constexpr auto DEFAULT_TIMEOUT = 5.0;

MoteurFengtian::MoteurFengtian(Emulator* emu, Logger* log) :
  SSEngine("Power flow with Lanz method (based on Emulator)", log),
  _emu(emu) {

  // ----- Prepare properties -----
  property_type tempPt;
  tempPt.key = MFT_PROPERTY_FLATSTART;
  tempPt.dataType = PROPERTYT_DTYPE_BOOL;
  tempPt.name = "Flat start";
  tempPt.description = "Start power flow computation from a flat point, ie. |V|=1 ang(V)=0 for all buses";
  tempPt.defaultValue = true; // static_cast<bool>(true);
  _properties[tempPt] = tempPt.defaultValue;

  tempPt.key = MFT_PROPERTY_BETA1;
  tempPt.dataType = PROPERTYT_DTYPE_DOUBLE;
  tempPt.name = "Beta 1";
  tempPt.description = "Beta 1 coefficient";
  tempPt.defaultValue = static_cast<double>(0.1);
  tempPt.minValue = static_cast<double>(1e-3);
  tempPt.maxValue = static_cast<double>(1.0);
  _properties[tempPt] = tempPt.defaultValue;

  tempPt.key = MFT_PROPERTY_BETA2;
  tempPt.dataType = PROPERTYT_DTYPE_DOUBLE;
  tempPt.name = "Beta 2";
  tempPt.description = "Beta 2 coefficient";
  tempPt.defaultValue = static_cast<double>(0.1);
  tempPt.minValue = static_cast<double>(1e-3);
  tempPt.maxValue = static_cast<double>(1.0);
  _properties[tempPt] = tempPt.defaultValue;

  tempPt.key = MFT_PROPERTY_PTOL;
  tempPt.dataType = PROPERTYT_DTYPE_DOUBLE;
  tempPt.name = "P convergeance tolerance";
  tempPt.description = "Termination tolerance on per unit P mismatch";
  tempPt.defaultValue = static_cast<double>(1e-2);
  tempPt.minValue = static_cast<double>(1e-14);
  tempPt.maxValue = static_cast<double>(1e-1);
  _properties[tempPt] = tempPt.defaultValue;

  tempPt.key = MFT_PROPERTY_QTOL;
  tempPt.dataType = PROPERTYT_DTYPE_DOUBLE;
  tempPt.name = "Q convergeance tolerance";
  tempPt.description = "Termination tolerance on per unit Q mismatch";
  tempPt.defaultValue = static_cast<double>(1e-2);
  tempPt.minValue = static_cast<double>(1e-14);
  tempPt.maxValue = static_cast<double>(1e-1);
  _properties[tempPt] = tempPt.defaultValue;

  tempPt.key = MFT_PROPERTY_MAXIT;
  tempPt.dataType = PROPERTYT_DTYPE_INT;
  tempPt.name = "Maximum iteration count";
  tempPt.description = "Maximum number of iteration of the algorithm";
  tempPt.defaultValue = static_cast<int>(20);
  tempPt.minValue = static_cast<int>(1);
  tempPt.maxValue = static_cast<int>(127);
  _properties[tempPt] = tempPt.defaultValue;

  tempPt.key = MFT_PROPERTY_METHOD;
  tempPt.dataType = PROPERTYT_DTYPE_INT;
  tempPt.name = "Method";
  tempPt.description = "0: Guillaume's Power Flow; 1: DC Power Flow";
  tempPt.defaultValue = static_cast<int>(MFT_METHOD_GPF);
  tempPt.minValue = static_cast<int>(MFT_METHOD_GPF);
  tempPt.maxValue = static_cast<int>(MFT_METHOD_DC);
  _properties[tempPt] = tempPt.defaultValue;

  tempPt.key = MFT_PROPERTY_TRIGD;
  tempPt.dataType = PROPERTYT_DTYPE_INT;
  tempPt.name = "Cycle trigger delay";
  tempPt.description = "Number of FPGA clock cycles between two computation iterations; -1: auto; 0+: manual";
  tempPt.defaultValue = 1050;
  tempPt.minValue = -1;
  tempPt.maxValue = numeric_limits<int>::max();
  _properties[tempPt] = tempPt.defaultValue;
}

int MoteurFengtian::resetGPF() const{
  int ans(0);
  constexpr size_t address(GPF_ADDR_START);
  vector<uint32_t> const encoding605(1, GPF_WRCODE_RESET);
  size_t const sliceCount = _emu->getHwSliceCount();
  for (size_t sliceId_(0); sliceId_!=sliceCount; ++sliceId_){
    ans |= _emu->usbWrite(sliceId_, address, encoding605);
  }
  if (ans) return 1;
  else return 0;
}

int MoteurFengtian::do_solvePowerFlow(Powersystem const& pws, ublas::vector<complex>& V) const{

  ScopedTimer const t; // prints the elapsed time when it goes out of scope

  // Before entering into the power flow main routine, check that the power system
  // has been validated
  if (pws.status()!=PWSSTATUS_VALID && pws.status()!=PWSSTATUS_PF) return 1;
//  if ( pws.status() == PWSSTATUS_PF )
//    // Nothing to do!
//    return 0;

  // ----- Retrieve options -----
  /* method      :

     flatStart   :
     beta1       :
     beta2       :
     Ptolerance  :
     Qtolerance  :
     maxIterCount:
     trigDelay   :
  */
  int method = 0;
  bool flatStart = false;
  double beta1 = NAN;
  double beta2 = NAN;
  double Ptolerance = NAN;
  double Qtolerance = NAN;
  size_t maxIterCount = 0;
  int trigDelay = 0;
  _getOptions(method, flatStart, beta1, beta2, Ptolerance, Qtolerance, maxIterCount, trigDelay);

  // Initialize output voltages
  bool converged(false);
  size_t const busCount = pws.getBusCount();
  V.resize(busCount);
  for (size_t k(0); k!=busCount; ++k){
    Bus const* bus = pws.getBus(k);
    if (flatStart) V(k) = complex(1,0);
    else           V(k) = polar(bus->V,bus->theta);
  }

  switch (method){
  /*****************************************************************************
   * GUILLAUME (LANZ) POWER FLOW METHOD
   ****************************************************************************/
  case MFT_METHOD_GPF:{
    cout << "MoteurFengtian using GPF" << endl;
    int const ans = _gpf(pws, V, converged, beta1, beta2, Ptolerance, Qtolerance, maxIterCount, trigDelay);
    if (ans){
      cout << "MoteurFengtian::_gpf() failed with code " << ans << endl;
      return 100+MFT_METHOD_GPF;
    }
    break;
  }

  /*****************************************************************************
   * DC POWER FLOW METHOD
   ****************************************************************************/

  case MFT_METHOD_DC:{
    cout << "MoteurFengtian using DC PF" << endl;
    int const ans = _dcpf(pws, V, converged);
    if (ans){
      cout << "MoteurFengtian::_dcpf() failed with code " << ans << endl;
      return 100+MFT_METHOD_DC;
    }
    break;
  }

  /* Invalid method type */
  default: return 99;
  }

  if (!converged) return 2;
  return 0;
}

void MoteurFengtian::_getOptions(int& method,
                                 bool& flatStart, double& beta1, double& beta2,
                                 double& Ptolerance, double& Qtolerance,
                                 size_t& maxIterCount, int& trigDelay) const{
  // Retrieve boost::any properties
  boost::any anyFlatStart    = _getPropertyValueFromKey(MFT_PROPERTY_FLATSTART);
  boost::any anyBeta1        = _getPropertyValueFromKey(MFT_PROPERTY_BETA1);
  boost::any anyBeta2        = _getPropertyValueFromKey(MFT_PROPERTY_BETA2);
  boost::any anyPtolerance   = _getPropertyValueFromKey(MFT_PROPERTY_PTOL);
  boost::any anyQtolerance   = _getPropertyValueFromKey(MFT_PROPERTY_QTOL);
  boost::any anyMaxIterCount = _getPropertyValueFromKey(MFT_PROPERTY_MAXIT);
  boost::any anyMethod       = _getPropertyValueFromKey(MFT_PROPERTY_METHOD);
  boost::any anyTrigDelay    = _getPropertyValueFromKey(MFT_PROPERTY_TRIGD);
  // Store them in output arguments
  flatStart    = boost::any_cast<bool>(anyFlatStart);
  beta1        = boost::any_cast<double>(anyBeta1);
  beta2        = boost::any_cast<double>(anyBeta2);
  Ptolerance   = boost::any_cast<double>(anyPtolerance);
  Qtolerance   = boost::any_cast<double>(anyQtolerance);
  int const intMaxIterCount = boost::any_cast<int>(anyMaxIterCount); // interface with boost::any has to be int
  maxIterCount = static_cast<size_t>(intMaxIterCount);
  method       = boost::any_cast<int>(anyMethod);
  trigDelay    = boost::any_cast<int>(anyTrigDelay);
}

// cppcheck does not see that V(k) = ... writes to V
// cppcheck-suppress constParameterReference
int MoteurFengtian::_gpf(Powersystem const& pws, ublas::vector<complex>& V, bool& converged,
                         double beta1, double beta2, double Ptolerance, double Qtolerance, size_t maxIterCount, int trigDelay) const{

  size_t const busCount = pws.getBusCount();

  // Map & fit & encode pws & end calib. mode
  int ans = _emu->preconditionEmulator(EMU_OPTYPE_GPF);
  if (ans) return ans;

  // Get sliceDeviceMap
  size_t const sliceCount = _emu->getHwSliceCount(); // _emu->encoding.size()
  vector<int> devId(sliceCount);
  for(size_t k(0); k!=sliceCount; ++k)
    devId[k] = _emu->sliceDeviceMap(k);

  // Finalize encoding
  // --- beta
  int32_t tempMSB = 0, tempLSB = 0;
  encoder::detail::form_word(beta2, 11, 10, false, &tempMSB);
  encoder::detail::form_word(beta1, 11, 10, false, &tempLSB);
  int32_t const tempBeta = (tempMSB<<16) | (tempLSB);
  // --- tolerance
  encoder::detail::form_word(Qtolerance, 16, 11, false, &tempMSB);
  encoder::detail::form_word(Ptolerance, 16, 11, false, &tempLSB);
  int32_t const tempTol = (tempMSB<<16) | (tempLSB);
  // --- max iteration
  constexpr auto mask7 = auxiliary::lowBits<int32_t>(7);
  auto tempMaxIter = static_cast<int32_t>(maxIterCount);
  tempMaxIter &= mask7;
  for (size_t k(0); k!=sliceCount; ++k){
    _emu->encoding[k][GPF_ADDR_BETA-1]    = tempBeta;
    _emu->encoding[k][GPF_ADDR_MAXITER-1] = tempMaxIter;
    _emu->encoding[k][GPF_ADDR_TOL-1]     = tempTol;
  }
  // --- trigDelay
  for (size_t k(0); k!=sliceCount; ++k){
    Slice const* sl = &_emu->emuhw()->sliceSet[k];
    uint32_t temp = 0;
    // if the slice pipelines are not empty then the LSB of _emu->encoding[k][381] is not left 0
    if (sl->dig.pipe_GPFPQ.element_count()!=0 || sl->dig.pipe_GPFslack.element_count()!=0)
      temp = trigDelay;
    constexpr auto mask30 = auxiliary::lowBits<uint32_t>(30);
    temp &= mask30;                      // mask for 30 bits
    encoder::stamp_NIOS_confirm(temp);   // stamp with 0b11xx..xx
    _emu->encoding[k][381] = temp;       // update encoding
  }

  // Finally write the modified _emu->encoding vector to the devices
  cout << "Writing encoding ..." << endl;
  ans = _emu->writeEncoding(false);
  if (ans) return 42;

  // Determine the start codes
  vector<unsigned int> _niosStartCodes(sliceCount,0); // start code for each emulator slice
  for (size_t sliceId_(0); sliceId_!=sliceCount; ++sliceId_){
    Slice const* sl = &_emu->emuhw()->sliceSet[sliceId_];
    if (   sl->dig.pipe_GPFPQ.element_count()   ==0
        && sl->dig.pipe_GPFslack.element_count()==0)  // if all pipelines empty
      _niosStartCodes[sliceId_] = GPF_WRCODE_HIZ; // then start code=6666 (==slice in HiZ)
    else
      _niosStartCodes[sliceId_] = GPF_WRCODE_START; // if not empty normal start
  }

  // Write the start codes
  cout << "Writing start codes ..." << endl;
  size_t address(GPF_ADDR_START);
  vector<uint32_t> encoding605(1);
  for (size_t sliceId_(0); sliceId_!=sliceCount; ++sliceId_){
    cout << "slice: " << sliceId_ << " start_code: " << _niosStartCodes[sliceId_] << endl;
    encoding605[0] = _niosStartCodes[sliceId_];
    ans = _emu->usbWrite(devId[sliceId_], address, encoding605);
  }
  if (ans) return 43;

  // Check convergeance (read stop code)
  cout << "Polling convergence flag ... ";
  ans = _waitForGPFConvergence(10.0, converged);
  if (ans) return 44;
  if (converged)
    cout << "converged! (" << GPF_RDCODE_CONVERGED << ")" << endl;
  else
    cout << "not converged! (" << GPF_RDCODE_NOTCONVERGED << ")" << endl;

  vector<uint32_t> readBuffer;
  // Read number of iterations by the algorithm
  address = GPF_ADDR_ITERCOUNT;
  ans = _emu->usbRead(devId[0], address, 1, readBuffer);
  if (ans) return 45;
  auto iterCount = static_cast<size_t>(readBuffer[0]);
  cout << "Iteration count (address " << GPF_ADDR_ITERCOUNT << "): " << iterCount << endl;

  // Retrieve the mapping of the buses
  vector<MappingPosition> busMap(busCount);
  for (size_t k(0); k!=busCount; ++k){
    Bus const* bus = pws.getBus(k);
    MappingPosition tempMapPos; size_t tempEmbrPos = 0; // tempEmbrPos redundant (pointer not used)
    _emu->mmd()->getElementMapping(PWSMODELELEMENTTYPE_BUS, bus->extId, &tempMapPos, &tempEmbrPos);
    busMap[k] = tempMapPos;
  }

  // Read and actual voltage results & update results
  cout << "Reading results ... " << endl;
  address = GPF_ADDR_RESULTS;
  for (size_t sliceId_(0); sliceId_!=sliceCount; ++sliceId_){
    using auxiliary::operator <<;

    // Read results for sliceId_
    ans = _emu->usbRead(devId[sliceId_], address, 24, readBuffer);
    if (ans) return 47; // results not read
    cout << "readBuffer: " << readBuffer << endl;
    // Parse them for sliceId_
    vector<complex> out;
    _parseVoltage(readBuffer,out);
    cout << "readBuffer (parsed): " << out << endl;

    // Check which buses will have results on this slice
    GPFPQPipeline const* pipe = &_emu->emuhw()->sliceSet[sliceId_].dig.pipe_GPFPQ;
    for (size_t k(0); k!=busMap.size(); ++k){
      MappingPosition const tempMapPos = busMap[k];
      if (tempMapPos.tab == static_cast<int>(sliceId_)){
        // For these results, get index in the PQPipeline of the slice
        int const tempRow = tempMapPos.row;
        int const tempCol = tempMapPos.col;
        int const tempIndex = pipe->search_element(tempRow,tempCol);
        // If found in the pipeline the respective V result is updated
        if (tempIndex >= 0)
          V(k) = out[tempIndex];
      }
    }
  }

  // TEMPORARILY COMMENTED; GPF CAN/SHOULD BE RESET FROM THE AUXILIARY TAB
//    ans = resetGPF();
//    if (ans) return 46;
  cout << "WARNING: GPF reset skipped! Please manually reset using the auxiliary tab!" << endl;
  return 0;
}

int MoteurFengtian::_waitForGPFConvergence(double timeout_, bool& converged) const{
  // If timeout negative then default to 5 seconds
  double const timeout=(timeout_>0)?timeout_:DEFAULT_TIMEOUT;

  // Retrieve device ids for slices
  size_t const sliceCount = _emu->getHwSliceCount();
  vector<int> devId(sliceCount);
  for(size_t k(0); k!=_emu->getHwSliceCount();++k)
    devId[k] = _emu->sliceDeviceMap(k);

  // Set a time threshold of 'timeout' seconds for the operation
  double elapsedTime = 0;
  PrecisionTimer timer; // counts in seconds
  timer.Start();

  vector<uint32_t> readBuffer;
  while (elapsedTime<timeout){
    int const ans = _emu->usbRead(devId[0], GPF_ADDR_STOP, 1, readBuffer);
    if (ans) return 2;
    if (readBuffer[0]==GPF_RDCODE_CONVERGED){
      converged = true;
      return 0;
    }
    if (readBuffer[0]==GPF_RDCODE_NOTCONVERGED){
      converged = false;
      return 0;
    }
    // Update timer
    elapsedTime += timer.Stop();
    timer.Start();
  }
//  converged = false;
  return 1;
}

void MoteurFengtian::_parseVoltage(vector<uint32_t> const& val, vector<complex>& out) const{
  out.resize(val.size(),complex(0.0,0.0));
  // Vector val contains signed 0x0000Q2.14 format numbers
  constexpr unsigned int bit16 = (1<<15);
  constexpr unsigned int signExpansionL = ~auxiliary::lowBits<unsigned int>(16);
  for ( size_t k = 0 ; k != val.size() ; ++k ){
    auto LSB = static_cast<int32_t>( val[k]&0x0000FFFF );
    auto MSB = static_cast<int32_t>( (val[k]&0xFFFF0000)>>16 );
    if (LSB&bit16) // get sign
      LSB |= static_cast<int32_t>(signExpansionL);
    if (MSB&bit16) // get sign
      MSB |= static_cast<int32_t>(signExpansionL);

    double const temp_real = static_cast<double>(LSB) / static_cast<double>(1<<14);
    double const temp_imag = static_cast<double>(MSB) / static_cast<double>(1<<14);
    out[k] = complex(temp_real,temp_imag);
  }
}

int MoteurFengtian::_dcpf(Powersystem const& pws, ublas::vector<complex> const& V,
                          bool& converged) const{
  size_t const busCount = pws.getBusCount();
  size_t const N = busCount;

  ublas::vector<double> Va(busCount), Vm(busCount);
  for (size_t k(0); k!=busCount; ++k){
    Va(k) = std::arg(V(k));
    Vm(k) = std::abs(V(k));
  }
  // Reset voltage magnitudes to 1
  for (size_t k(0); k!=N; ++k) Vm(k) = 1.;

  // Map & fit & encode pws & end calib. mode
  int ans = _emu->preconditionEmulator(EMU_OPTYPE_DCPF);
  if (ans) return ans;

  // Finally write the modified _emu->encoding vector to the devices
  cout << "Writing encoding ..." << endl;
  ans = _emu->writeEncoding(false);
  if (ans) return 42;

  // Get the slice-device mapping
  cout << "Getting slice-device mapping ... " << endl;
  size_t const sliceCount = _emu->getHwSliceCount();
  vector<int> devId(sliceCount);
  for(size_t k(0); k!=_emu->getHwSliceCount();++k)
    devId[k] = _emu->sliceDeviceMap(k);

  // Determine whether a slice is empty or not
  cout << "Determining empty slices ... " << endl;
  vector<unsigned int> _niosStartCodes(sliceCount,0); // start code for each emulator slice
  vector<bool> empty(sliceCount, true);
  for (size_t sliceId_(0); sliceId_!=sliceCount; ++sliceId_){
    Slice const* sl = &_emu->emuhw()->sliceSet[sliceId_];
    for (size_t k(0); k<MAX_VERATOMCOUNT; k++){
      for (size_t m(0); m!=MAX_HORATOMCOUNT; ++m){
        if (sl->dig.injectionTypes.at(k).at(m)==NODE_IINJECTION){
          empty[sliceId_]=false;
          k=MAX_VERATOMCOUNT; // to break the outer loop
          break;              // to break the inner loop
        }
      }
    }
  }
  // Determine the start codes
  cout << "Determining start codes ... " << endl;
  for (size_t sliceId_(0); sliceId_!=sliceCount; ++sliceId_){
    if (empty[sliceId_])                             // if all pipelines empty
      _niosStartCodes[sliceId_] = DCPF_WRCODE_HIZ;   // then slice in HiZ)
    else                                             // if not empty
      _niosStartCodes[sliceId_] = DCPF_WRCODE_START; // normal start
  }

  // Write the start codes
  cout << "Writing start codes ..." << endl;
  size_t address(DCPF_ADDR_START);
  vector<uint32_t> encoding605(1);
  for (size_t sliceId_(0); sliceId_!=sliceCount; ++sliceId_){
    cout << "slice: " << sliceId_ << " start_code: " << _niosStartCodes[sliceId_] << endl;
    encoding605[0] = _niosStartCodes[sliceId_];
    ans = _emu->usbWrite(devId[sliceId_], address, encoding605);
  }
  if (ans) return 43;

//    // Retrieve the mapping of the buses
//    cout << "Retrieving mapping of buses ... " << endl;
//    vector<MappingPosition> busMap(busCount);
//    for (size_t k(0); k!=busCount; ++k){
//      Bus const* bus = pws.getBus(k);
//      MappingPosition tempMapPos; size_t tempEmbrPos; // tempEmbrPos redundant (pointer not used)
//      _emu->mmd()->getElementMapping(PWSMODELELEMENTTYPE_BUS, bus->extId, &tempMapPos, &tempEmbrPos);
//      busMap[k] = tempMapPos;
//    }

  // Read and actual voltage results & update results
  vector<uint32_t> readBuffer;
  cout << "Reading results ... " << endl;
  address = DCPF_ADDR_RESULTS;
  for (size_t sliceId_(0); sliceId_!=sliceCount; ++sliceId_){
    using auxiliary::operator <<;

    // Read results for sliceId_
    ans = _emu->usbRead(devId[sliceId_], address, 24, readBuffer);
    if (ans) return 44; // results not read
    cout << "readBuffer: " << readBuffer << endl;

    // TODO
  }

  // TODO

//    // Update voltage
//    for (size_t k=0;k!=N;++k){
//      V(k) = polar(Vm(k),Va(k));
//    }

  converged = false; // TODO
  return ans;
}
