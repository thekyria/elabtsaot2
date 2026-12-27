#ifndef CYUSB_IMP_H
#define CYUSB_IMP_H

// Implementation of the CyUSB interface on top of Cypress CyAPI.
//
// This header was missing from the repository and was reconstructed from
// src/cyusb_imp.cpp. The member layout and the constant values below were
// read back from the prebuilt lib/CyUSB.dll (x86) that the repository kept
// until 2.1.0, so they match the
// original build, except that SIZETOSENDDATA and SIZEINDATA were enlarged:
// the original sizes (0xFFFF and 0x8000) could overflow when the command
// buffers or the GPIF read count were near their limits.

#include <windows.h> // IWYU pragma: keep (CyAPI.h needs it included first)
#include "CyAPI.h"

#include "cyusb.h"

#include <cstring> // strcpy
#include <cwchar>  // wcscpy
#include <array>
#include <vector>
using std::vector;

// Max 16-bit words queued per device in the write command buffer
constexpr auto SIZEBUFFERWRITE = 0x8000;
// Max 16-bit words queued per device in the read command buffer
constexpr auto SIZEBUFFERREAD = 0x8000;
// Max 16-bit words a single sendData() may read back over GPIF
constexpr auto MAXGPIFCOUNTER = 0xFFFF;
// Size, in 16-bit words, of the per-device outgoing packet buffer:
// 2 header words + a full read buffer + a full write buffer
constexpr auto SIZETOSENDDATA = 2 + SIZEBUFFERREAD + SIZEBUFFERWRITE;
// Size, in 16-bit words, of the shared incoming data buffer:
// sendData() reads back up to MAXGPIFCOUNTER words
constexpr auto SIZEINDATA = MAXGPIFCOUNTER;

class CyUSB_impl : public CyUSB {

 public:

  virtual ~CyUSB_impl() = default;

  // Creation/destruction
  void CYUSBAPI destroy() override;
  int CYUSBAPI init() override;

  // Information
  int CYUSBAPI deviceCount(int* ans) const override;
  // --- Device specific ---
  int CYUSBAPI isHighSpeed(int devId, bool* ans) const override;
  int CYUSBAPI USBVersion(int devId, int* ans) const override;
  int CYUSBAPI deviceClass(int devId, int* ans) const override;
  int CYUSBAPI deviceName(int devId, char* ans) const override;
  int CYUSBAPI deviceProtocol(int devId, int* ans) const override;
  int CYUSBAPI friendlyName(int devId, char* ans) const override;
  int CYUSBAPI isOpen(int devId, bool* ans) const override;
  int CYUSBAPI manufacturer(int devId, wchar_t* ans) const override;
  int CYUSBAPI maxPower(int devId, int* ans) const override;
  int CYUSBAPI powerState(int devId, int* ans) const override;
  int CYUSBAPI product(int devId, wchar_t* ans) const override;
  int CYUSBAPI productId(int devId, int* ans) const override;
  int CYUSBAPI serialNumber(int devId, wchar_t* ans) const override;
  int CYUSBAPI languageId(int devId, int* ans) const override;
  int CYUSBAPI USBAddress(int devId, int* ans) const override;
  int CYUSBAPI USBControlerDriver(int devId, unsigned long* ans) const override;
  int CYUSBAPI vendorId(int devId, int* ans) const override;
  // --- Endpoint specific ---
  int CYUSBAPI endpointCount(int devId, int* ans) const override;
  int CYUSBAPI endpoint_address(int devId, int epId, int* ans) const override;
  int CYUSBAPI endpoint_attributes(int devId, int epId, int* ans) const override;
  int CYUSBAPI endpoint_isIn(int devId, int epId, bool* ans) const override;
  int CYUSBAPI endpoint_maxPacketSize(int devId, int epId, int* ans) const override;
  int CYUSBAPI endpoint_lastErrorCode(int devId, int epId, unsigned long* ans) const override;
  int CYUSBAPI endpoint_timeout(int devId, int epId, unsigned long* ans) const override;
  int CYUSBAPI set_endpoint_timeout(int devId, int epId, unsigned long val) override;

  // Read/write
  int CYUSBAPI addWriteCommand(int devId, unsigned short word_count, unsigned short start_address, unsigned short const* p_data) override;
  int CYUSBAPI addReadCommand(int devId, unsigned short word_count, unsigned short start_address) override;
  int CYUSBAPI sendData(int devId, unsigned short* p_readData, unsigned short readData_dim1) override;

 private:

  // Returns 0 if the connected devices match _dev, non-zero otherwise
  int CYUSBAPI _checkChange() const;

  // Reads back the data asked for by the queued read commands of devId, and
  // writes each command's words to its row of p_readData (readData_dim1
  // words long)
  void _receiveReadData(int devId, unsigned short* p_readData, unsigned short readData_dim1);

  vector<CCyUSBDevice*> _dev;                 // one per connected device
  vector< vector<unsigned short> > _rdComBuf; // queued read commands
  vector< vector<unsigned short> > _wrComBuf; // queued write commands
  vector< vector<unsigned short> > _toSendData; // outgoing packet buffer
  std::array<unsigned short, SIZEINDATA> _inData{}; // incoming data buffer
  vector<unsigned int> _gpifCount;            // words to read back per device
  vector<CCyUSBEndPoint*> _inEndpoint;        // EndPoints[4] per device
  vector<CCyUSBEndPoint*> _outEndpoint;       // EndPoints[3] per device

};

#endif // CYUSB_IMP_H
