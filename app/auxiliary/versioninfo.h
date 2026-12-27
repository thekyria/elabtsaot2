/*!
\file versioninfo.h
\brief The versions of the application and of the CyUSB library

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federale de Lausanne
*/

#ifndef VERSIONINFO_H
#define VERSIONINFO_H

#include <string>

namespace elabtsaot::versioninfo {

//! The application's version, set by project() in app/CMakeLists.txt
char const* application();

//! The version the loaded CyUSB library reports; empty in a build without it
std::string cyusb();

}  // namespace elabtsaot::versioninfo

#endif // VERSIONINFO_H
