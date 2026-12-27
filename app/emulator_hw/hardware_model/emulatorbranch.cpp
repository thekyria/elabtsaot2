
#include "emulatorbranch.h"
using namespace elabtsaot;

// --- setters ---

int EmulatorBranch::set_pot_near_rab( double val, bool updateTap){ return _pot_near.set_rab( val, updateTap ); }
int EmulatorBranch::set_pot_near_rw( double val, bool updateTap){ return _pot_near.set_rw( val, updateTap ); }
int EmulatorBranch::set_pot_near_r(double pot_near_r, double* p_r_mismatch ){ return _pot_near.set_r(pot_near_r, p_r_mismatch); }

int EmulatorBranch::set_pot_far_rab( double val, bool updateTap){ return _pot_far.set_rab( val, updateTap ); }
int EmulatorBranch::set_pot_far_rw( double val, bool updateTap){ return _pot_far.set_rw( val, updateTap ); }
int EmulatorBranch::set_pot_far_r(double pot_far, double* p_rMismatch_far){ return _pot_far.set_r(pot_far, p_rMismatch_far); }
