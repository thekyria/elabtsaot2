/*!
\file emulatorbranch.h
\brief Definition file for class EmulatorBranch

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef EMULATORBRANCH_H
#define EMULATORBRANCH_H

#include "potentiometer.h"

namespace elabtsaot{

//! Class representing a branch of the hardware emulator
/*! Emulator branches are an integral part of atoms. They physically connect the
  node of one atom to the node of another adjacent atom in the analog grid.
  \warning This class is part of the emulator_hw classes that provide a software
  representation of the hardware emulator developed at ELAB. As such, changes in
  hardware are reflected in the software classes. For more information on the
  hardware of the project contact: guillaume dot lanz at epfl dot ch (hw team
  leader)

  \author thekyria
  \date Sep 2013 */
class EmulatorBranch{

 public:

  constexpr EmulatorBranch(); //!< Default constructor
  constexpr int reset( bool complete );

  /*! Getters of private members of the class */
  //@{
  constexpr bool sw_sc() const;                    //!< getter for _sw_sc
  constexpr bool sw_mid() const;                   //!< getter for _sw_mid

  constexpr double pot_near_rab() const;           //!< getter for _pot_near._rab
  constexpr double pot_near_rw() const;            //!< getter for _pot_near._rw
  constexpr double pot_near_r() const;             //!< getter for _pot_near._r
  constexpr double pot_near_getRMin() const;
  constexpr double pot_near_getRMax() const;       //!< wrapper for _pot_near.getRMax
  constexpr unsigned int pot_near_tap() const;     //!< getter for _pot_near._tap
  constexpr unsigned int pot_near_tap_max() const; //!< getter for _pot_near._tap_max
  constexpr bool pot_near_sw() const;              //!< getter for _pot_near._sw
  constexpr bool pot_near_swA() const;             //!< getter for _pot_near._swA

  constexpr double pot_far_rab() const;            //!< getter for _pot_far._rab
  constexpr double pot_far_rw() const;             //!< getter for _pot_far._rw
  constexpr double pot_far_r() const;              //!< getter for _pot_far._r
  constexpr double pot_far_getRMin() const;
  constexpr double pot_far_getRMax() const;        //!< wrapper for _pot_far.getRMax
  constexpr unsigned int pot_far_tap() const;      //!< getter for _pot_far._tap
  constexpr unsigned int pot_far_tap_max() const;  //!< getter for _pot_far._tap_max
  constexpr bool pot_far_sw() const;               //!< getter for _pot_far._sw
  constexpr bool pot_far_swA() const;              //!< getter for _pot_far._swA
  //@}

  /*! Setters of private members of the class */
  //@{
  constexpr void set_sw_sc( bool isShortCircuited); //!< setter for _sw_sc
  constexpr void set_sw_mid( bool isGrounded); //!< setter for _sw_mid

  int set_pot_near_rab( double val, bool updateTap ); //!< setter for _pot_near._rab
  int set_pot_near_rw( double val, bool updateTap ); //!< setter for _pot_near._rw
  int set_pot_near_r( double pot_near_r, double* p_r_mismatch ); //!< setter for _pot_near._r
  constexpr int set_pot_near_tap( unsigned int val ); //!< setter for _pot_near._tap
  constexpr void set_pot_near_sw( bool val ); //!< setter for _pot_near._sw

  int set_pot_far_rab( double val, bool updateTap ); //!< setter for _pot_far._rab
  int set_pot_far_rw( double val, bool updateTap ); //!< setter for _pot_far._rw
  int set_pot_far_r( double pot_far_r, double* p_r_mismatch ); //!< setter for _pot_far._r
  constexpr int set_pot_far_tap( unsigned int val ); //!< setter for _pot_far._tap
  constexpr void set_pot_far_sw( bool val ); //!< setter for _pot_far._s
  //@}

 private:

  bool _sw_sc{false}; //!< Switch that short circuits the branch
  bool _sw_mid{false}; //!< Switch that grounds the midpoint of the branch
  Potentiometer _pot_near; //!< Potentiometer at near end of the branch
  Potentiometer _pot_far; //!< Potentiometer at far end of the branch
};

constexpr EmulatorBranch::EmulatorBranch():
    _pot_near(), _pot_far() {}

constexpr int EmulatorBranch::reset( bool complete ){
  _sw_sc = false;
  _sw_mid = false;
  int ans(0);
  ans |= _pot_near.reset(complete);
  ans |= _pot_far.reset(complete);
  return ans;
}
constexpr bool EmulatorBranch::sw_sc() const{ return _sw_sc; }
constexpr bool EmulatorBranch::sw_mid() const{ return _sw_mid; }
constexpr double EmulatorBranch::pot_near_rab() const{ return _pot_near.rab(); }
constexpr double EmulatorBranch::pot_near_rw() const{ return _pot_near.rw(); }
constexpr double EmulatorBranch::pot_near_r() const{ return _pot_near.r(); }
constexpr double EmulatorBranch::pot_near_getRMin() const{ return _pot_near.getRMin(); }
constexpr double EmulatorBranch::pot_near_getRMax() const{ return _pot_near.getRMax(); }
constexpr unsigned int EmulatorBranch::pot_near_tap() const{ return _pot_near.tap(); }
constexpr unsigned int EmulatorBranch::pot_near_tap_max() const{ return _pot_near.tap_max(); }
constexpr bool EmulatorBranch::pot_near_sw() const{ return _pot_near.sw(); }
constexpr bool EmulatorBranch::pot_near_swA() const{ return _pot_near.swA(); }
constexpr double EmulatorBranch::pot_far_rab() const{ return _pot_far.rab(); }
constexpr double EmulatorBranch::pot_far_rw() const{ return _pot_far.rw(); }
constexpr double EmulatorBranch::pot_far_r() const{ return _pot_far.r(); }
constexpr double EmulatorBranch::pot_far_getRMin() const{ return _pot_far.getRMin(); }
constexpr double EmulatorBranch::pot_far_getRMax() const{ return _pot_far.getRMax(); }
constexpr unsigned int EmulatorBranch::pot_far_tap() const{ return _pot_far.tap(); }
constexpr unsigned int EmulatorBranch::pot_far_tap_max() const{ return _pot_far.tap_max(); }
constexpr bool EmulatorBranch::pot_far_sw() const{ return _pot_far.sw(); }
constexpr bool EmulatorBranch::pot_far_swA() const{ return _pot_far.swA(); }
constexpr void EmulatorBranch::set_sw_sc(bool val){ _sw_sc = val; }
constexpr void EmulatorBranch::set_sw_mid(bool val){ _sw_mid = val; }
constexpr int EmulatorBranch::set_pot_near_tap( unsigned int val ){ return _pot_near.set_tap(val); }
constexpr void EmulatorBranch::set_pot_near_sw(bool val){ _pot_near.set_sw(val); }
constexpr int EmulatorBranch::set_pot_far_tap( unsigned int val ){ return _pot_far.set_tap(val); }
constexpr void EmulatorBranch::set_pot_far_sw(bool val){ _pot_far.set_sw(val); }

} // end of namespace elabtsaot

#endif // EMULATORBRANCH_H
