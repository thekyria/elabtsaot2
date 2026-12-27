// Helpers shared by the tests in app/tests/

#ifndef TESTSUPPORT_H
#define TESTSUPPORT_H

#include "branch.h"
#include "bus.h"
#include "powersystem.h"
#include "scenarioset.h"

#include <QString>

#include <string>

namespace elabtsaot::testsupport {

//! Tolerance of the tests' numerical comparisons
inline constexpr double kTol = 1e-6;

Bus makeBus(unsigned int extId, int type, double P, double Q, double V);

Branch makeBranch(unsigned int extId, int from, int to, double R, double X,
                  double B);

// A meshed three-bus system: slack bus 1 at 1.0 pu, PV bus 2 producing
// 0.4 pu at 1.02 pu, and a load of 0.8 + j0.3 pu at bus 3.
Powersystem threeBusSystem();

// Project file of the example 'name' in app/examples/
std::string exampleProject(QString const& name);

// Loads the example 'name': its power system, validated and, unless 'solve'
// is false, with the power flow solved, and its scenarios. Returns false if
// any step fails.
bool loadExample(QString const& name, Powersystem& pws, ScenarioSet& scs,
                 bool solve = true);

}  // namespace elabtsaot::testsupport

#endif // TESTSUPPORT_H
