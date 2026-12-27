
#ifndef CYUSB_H
#define CYUSB_H

#ifndef CYUSBAPI
// Tested with #if in cyusb.cpp, so it must stay a macro.
#define CYUSBAPI_OPTION 1 // NOLINT(cppcoreguidelines-macro-usage)
#define CYUSBAPI __stdcall
#endif // CYUSBAPI
// alternative(s): CYUSBAPI_OPTION 2, CYUSBAPI __cdecl

#ifndef CYDLL
#ifdef CYDLL_EXPORT
#define CYDLL __declspec(dllexport)
#else
#define CYDLL __declspec(dllimport)
#endif // CYDLL_EXPORT
#endif // CYDLL

class CyUSB{

 protected:

  // Released with destroy(), never deleted through this interface
  ~CyUSB() = default;

 public:

  // Creation/destruction
  virtual void CYUSBAPI destroy() = 0;
  virtual int CYUSBAPI init() = 0;

  // Information
  virtual int CYUSBAPI deviceCount(int* ans) const = 0;
  // --- Device specific ---
  virtual int CYUSBAPI isHighSpeed(int devId, bool* ans) const = 0;
  virtual int CYUSBAPI USBVersion(int devId, int* ans) const = 0;
  virtual int CYUSBAPI deviceClass(int devId, int* ans) const = 0;
  virtual int CYUSBAPI deviceName(int devId, char* ans) const = 0;
  virtual int CYUSBAPI deviceProtocol(int devId, int* ans) const = 0;
  //virtual int CYUSBAPI driverGUID(int devId, GUID* ans) = 0;
  virtual int CYUSBAPI friendlyName(int devId, char* ans) const = 0;
  //virtual int CYUSBAPI deviceDescriptor(int devId, PUSB_DEVICE_DESCRIPTOR ans) = 0;
  virtual int CYUSBAPI isOpen(int devId, bool* ans) const = 0;
  virtual int CYUSBAPI manufacturer(int devId, wchar_t* ans) const = 0;
  virtual int CYUSBAPI maxPower(int devId, int* ans) const = 0;
  virtual int CYUSBAPI powerState(int devId, int* ans) const = 0;
  virtual int CYUSBAPI product(int devId, wchar_t* ans) const = 0;
  virtual int CYUSBAPI productId(int devId, int* ans) const = 0;
  virtual int CYUSBAPI serialNumber(int devId, wchar_t* ans) const = 0;
  virtual int CYUSBAPI languageId(int devId, int* ans) const = 0;
  virtual int CYUSBAPI USBAddress(int devId, int* ans) const = 0;
  virtual int CYUSBAPI USBControlerDriver(int devId, unsigned long* ans) const = 0;
  virtual int CYUSBAPI vendorId(int devId, int* ans) const = 0;
  // --- Endpoint specific ---
  virtual int CYUSBAPI endpointCount(int devId, int* ans) const = 0;
  virtual int CYUSBAPI endpoint_address(int devId, int epId, int* ans) const = 0;
  virtual int CYUSBAPI endpoint_attributes(int devId, int epId, int* ans) const = 0;
  virtual int CYUSBAPI endpoint_isIn(int devId, int epId, bool* ans) const = 0;
  virtual int CYUSBAPI endpoint_maxPacketSize(int devId, int epId, int* ans) const = 0;
  virtual int CYUSBAPI endpoint_lastErrorCode(int devId, int epId, unsigned long* ans) const = 0;
  virtual int CYUSBAPI endpoint_timeout(int devId, int epId, unsigned long* ans) const = 0;
  virtual int CYUSBAPI set_endpoint_timeout(int devId, int epId, unsigned long val) = 0;

  // Read/write
  virtual int CYUSBAPI addWriteCommand(int devId, unsigned short word_count, unsigned short start_address, unsigned short const* p_data) = 0;
  virtual int CYUSBAPI addReadCommand(int devId, unsigned short word_count, unsigned short start_address) = 0;
  virtual int CYUSBAPI sendData(int devId, unsigned short* p_readData, unsigned short readData_dim1) = 0;

};

extern "C" CYDLL CyUSB* CYUSBAPI GetCyUSB(void);

// The library's own version, "major.minor.patch", set in cyusb/CMakeLists.txt
extern "C" CYDLL char const* CYUSBAPI CyUSBVersion(void);

#endif // CYUSB_H
