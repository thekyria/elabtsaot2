
#include "node.h"

#include <cmath>
using namespace elabtsaot;

// --- "setters" ---
int Node::set_real_pot_current_rab(double val, bool updateTap){ return _real_pot_current.set_rab( val, updateTap ); }
int Node::set_real_pot_current_rw(double val, bool updateTap){ return _real_pot_current.set_rw( val, updateTap ); }
int Node::set_real_pot_current_r(double val){ double rMismatch = NAN; return _real_pot_current.set_r(val, &rMismatch); }
int Node::set_real_pot_resistance_rab(double val, bool updateTap){ return _real_pot_resistance.set_rab( val, updateTap ); }
int Node::set_real_pot_resistance_rw(double val, bool updateTap){ return _real_pot_resistance.set_rw( val, updateTap ); }
int Node::set_real_pot_resistance_r(double val){ double rMismatch = NAN; return _real_pot_resistance.set_r(val, &rMismatch); }

int Node::set_imag_pot_current_rab(double val, bool updateTap){ return _imag_pot_current.set_rab( val, updateTap ); }
int Node::set_imag_pot_current_rw(double val, bool updateTap){ return _imag_pot_current.set_rw( val, updateTap ); }
int Node::set_imag_pot_current_r(double val){ double rMismatch = NAN; return _imag_pot_current.set_r(val, &rMismatch); }
int Node::set_imag_pot_resistance_rab(double val, bool updateTap){ return _imag_pot_resistance.set_rab( val, updateTap ); }
int Node::set_imag_pot_resistance_rw(double val, bool updateTap){ return _imag_pot_resistance.set_rw( val, updateTap ); }
int Node::set_imag_pot_resistance_r(double val){ double rMismatch = NAN; return _imag_pot_resistance.set_r(val, &rMismatch); }
