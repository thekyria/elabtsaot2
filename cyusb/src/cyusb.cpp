
// Selects dllexport in cyusb.h; must stay a macro.
#define CYDLL_EXPORT 1 // NOLINT(cppcoreguidelines-macro-usage)
#include "cyusb.h"

#include "cyusb_imp.h"

#ifndef CYUSB_VERSION // CMakeLists.txt passes its project() version
#define CYUSB_VERSION "unknown" // NOLINT(cppcoreguidelines-macro-usage)
#endif

// Export both decorated and undecorated names.
//   GetCyUSB     - Undecorated name, which can be easily used with GetProcAddress
//                Win32 API function.
//   _GetCyUSB@0  - Common name decoration for __stdcall functions in C language.
#if CYUSBAPI_OPTION==1 && defined(_M_IX86) // x86 only: x64 has no @N decoration
#pragma comment(linker, "/export:GetCyUSB=_GetCyUSB@0")
#pragma comment(linker, "/export:CyUSBVersion=_CyUSBVersion@0")
#endif

CyUSB* CYUSBAPI GetCyUSB(void){
  return dynamic_cast<CyUSB*>(new CyUSB_impl());
}

char const* CYUSBAPI CyUSBVersion(void){
  return CYUSB_VERSION;
}
