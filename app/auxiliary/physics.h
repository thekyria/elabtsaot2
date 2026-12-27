/*!
\file physics.h

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef PHYSICS_H
#define PHYSICS_H

namespace elabtsaot::physics{

enum Variable{
  TIME,
  ANGLE,
  ANGULAR_SPEED,
  VOLTAGE,
  POWER,
  CURRENT,
  UNKNOWN_VARIABLE
};

enum Unit{
  SECOND,
  RAD,
  RAD_PER_SECOND,
  VOLT,
  WATT,
  VAR,
  AMPERE,
  PU,
  UNKNOWN_UNIT
};

constexpr char const* variableToString( int variable ){
  switch ( variable ){
  case TIME: return "time";
  case ANGLE: return "angle";
  case ANGULAR_SPEED: return "angular speed";
  case VOLTAGE: return "voltage";
  case POWER: return "power";
  case CURRENT: return "current";
  default: return "unknown";
  }
}

constexpr int defaultUnitOfVariable( int variable ){
  switch ( variable ){
  case TIME: return SECOND;
  case ANGLE: return RAD;
  case ANGULAR_SPEED:
  case VOLTAGE:
  case POWER:
  case CURRENT: return PU;
  default: return UNKNOWN_VARIABLE;
  }
}

constexpr char const* unitToString( int unit ){
  switch ( unit ){
  case SECOND: return "second";
  case RAD: return "rad";
  case RAD_PER_SECOND: return "rad/second";
  case VOLT: return "volt";
  case WATT: return "watt";
  case VAR: return "var";
  case AMPERE: return "ampere";
  case PU: return "pu";
  default: return "unknown";
  }
}

} // end of namespace elabtsaot::physics

#endif // PHYSICS_H
