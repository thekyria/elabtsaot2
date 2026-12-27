
#include "versioninfo.h"

#ifdef ELABTSAOT2_CYUSB
#include "cyusb.h"
#endif

#include <string>

using namespace elabtsaot;

// not-constexpr: the header would need the version, which only this file has
char const* versioninfo::application(){
  return ELABTSAOT2_VERSION; // defined for this file by CMakeLists.txt
}

std::string versioninfo::cyusb(){
#ifdef ELABTSAOT2_CYUSB
  return CyUSBVersion();
#else
  return {};
#endif
}
