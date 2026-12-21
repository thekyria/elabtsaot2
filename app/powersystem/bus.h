/*!
\file bus.h
\brief Definition file for class Bus

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef BUS_H
#define BUS_H

#include <string>

namespace elabtsaot{

//! Bus type enumeration
enum BusType{
  BUSTYPE_SLACK = 0,   //!< Slack bus
  BUSTYPE_PV = 1,      //!< PV bus: P known, V magnitude known
  BUSTYPE_PQ = 2       //!< PQ bus: P known, Q known
};

class Bus{

 public:

  Bus();
  std::string serialize() const; //!< Serializes the contents of the powersystem bus into an std::string

  // ----- Static parameters -----
  unsigned int extId{0}; //!< External id of the bus
  std::string name; //!< Name of the bus
  int type{BUSTYPE_PQ}; //!< according to BusType
  double Gsh{0}; //!< Shunt conductance to ground at bus [pu]
  double Bsh{0}; //!< Shunt susceptance to ground at bus [pu]
  double baseKV{1}; //!< Voltage base at the bus [kV]

  // ----- Static variables -----
  double P{0}; //!< Steady state active power (P) generated at bus [pu]
  double Q{0}; //!< Steady state reactive power (Q) generated at bus [pu]
  double V{1}; //!< Steady state voltage magnitude at bus [pu]
  double theta{0}; //!< Steady state voltage angle at bus [rad]
};

} // end of namespace elabtsaot

#endif // BUS_H
