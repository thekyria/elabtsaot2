/*!
\file crashreporter.h
\brief Crash reports to Sentry, if the user agreed to them

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federale de Lausanne

The only file that uses the Sentry SDK is crashreporter.cpp, and only in a
build with -DELABTSAOT2_SENTRY=ON. In any other build no crash is reported,
and these functions do nothing.
*/

#ifndef CRASHREPORTER_H
#define CRASHREPORTER_H

#include <string>

class QSettings;
class QString;

namespace elabtsaot::crashreporter {

//! Whether the user agreed to send crash reports; no, unless they said so
bool userAgreed(QSettings const& settings);

//! Report crashes from now on, if the user agreed
/*!
  Without the user's agreement the SDK is not started at all: it writes no file
  and sends nothing.

  A crash report has a crash dump, which contains the program's environment
  variables. So this also removes the variables that keepsVariable() does not
  name from the environment of this process.

  Needs the organization and application names of QCoreApplication, which say
  where the settings and the reports not sent yet are.
  \param version of the application
  \param cyusbVersion version of the CyUSB library; empty if there is none
  \return whether crashes are reported
*/
bool start(std::string const& version, std::string const& cyusbVersion);

//! Stop reporting crashes; call it last
void stop();

//! Whether an environment variable stays when crashes are reported
/*!
  Those that Windows, Qt and this application use stay. The others can hold
  passwords and access tokens, and the application does not need them.
*/
bool keepsVariable(QString const& name);

//! Crash on purpose, to test the crash reports; only if crashes are reported
void testCrash();

}  // namespace elabtsaot::crashreporter

#endif // CRASHREPORTER_H
