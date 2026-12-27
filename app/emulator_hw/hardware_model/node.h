/*!
\file node.h
\brief Definition file for class Node

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef NODE_H
#define NODE_H

#include "potentiometer.h"

constexpr auto NODE_ADC_OFFSET_CORR_NOMINAL = 0.0;
constexpr auto NODE_ADC_GAIN_CORR_NOMINAL = 1.0;
constexpr auto NODE_DAC_RES = 12;
constexpr auto NODE_DAC_MAXOUT = 5.0;
constexpr auto NODE_DAC_OFFSET_CORR_NOMINAL = 0.0;
constexpr auto NODE_DAC_GAIN_CORR_NOMINAL = 1.0;

namespace elabtsaot{

/*! Class representing a node of the hardware emulator
  Nodes are an integral part of atoms. They represent the connection point of
  the ADC and DAC drivers interfacing the analog with the digital part of an
  emulator slice. Practically at a node occur all measurements and injections in
  the analog grid.

  Nodes are physically connect node of adjacent atoms with the
  emulator branches.

  Atom representation - the node appears as the central dot 'o' and the emulator
  branches as dashes '-, |, /' surrounding the node.
      |  /
      | /
      |/
   ---o---

  \sa Atom, EmulatorBranch

  \warning This class is part of the emulator_hw classes that provide a software
  representation of the hardware emulator developed at ELAB. As such, changes in
  hardware are reflected in the software classes. For more information on the
  hardware of the project contact: guillaume dot lanz at epfl dot ch (hw team
  leader)

  \author thekyria
  \date June 2011
*/
class Node{

 public:

  constexpr Node(); //!< Constructor - all node switches are open
  constexpr int reset(bool complete); //!< Resets the node - all node switches are opened

  // --- getters ---
  /*! \name Getters */
  //@{
  constexpr double real_pot_current_rab() const;          //!< getter for _real_pot_current._rab
  constexpr double real_pot_current_rw() const;           //!< getter for _real_pot_current._rw
  constexpr double real_pot_current_r() const;            //!< getter for _real_pot_current._r
  constexpr unsigned int real_pot_current_tap() const;    //!< getter for _real_pot_current._tap
  constexpr bool real_pot_current_sw() const;             //!< getter for _real_pot_current._sw
  constexpr bool real_pot_current_swA() const;            //!< getter for _real_pot_current._swA
  constexpr double real_pot_current_getRMax() const;
  constexpr double real_pot_resistance_rab() const;       //!< getter for _real_pot_resistance._rab
  constexpr double real_pot_resistance_rw() const;        //!< getter for _real_pot_resistance._rw
  constexpr double real_pot_resistance_r() const;         //!< getter for _real_pot_resistance._r
  constexpr unsigned int real_pot_resistance_tap() const; //!< getter for _real_pot_resistance._tap
  constexpr bool real_pot_resistance_sw() const;          //!< getter for _real_pot_resistance._sw
  constexpr bool real_pot_resistance_swA() const;         //!< getter for _real_pot_resistance._swA
  constexpr double real_pot_resistance_getRMax() const;
  //! Whether both (real and imag) current potentiometers can be set to r
  constexpr bool isCurrentRAchievable(double r) const;
  //! Whether both (real and imag) resistance to GND potentiometers can be set to r
  constexpr bool isResistanceRAchievable(double r) const;

  constexpr double imag_pot_current_rab() const;          //!< getter for _imag_pot_current._rab
  constexpr double imag_pot_current_rw() const;           //!< getter for _imag_pot_current._rw
  constexpr double imag_pot_current_r() const;            //!< getter for _imag_pot_current._r
  constexpr unsigned int imag_pot_current_tap() const;    //!< getter for _imag_pot_current._tap
  constexpr bool imag_pot_current_sw() const;             //!< getter for _imag_pot_current._sw
  constexpr bool imag_pot_current_swA() const;            //!< getter for _imag_pot_current._swA
  constexpr double imag_pot_current_getRMax() const;
  constexpr double imag_pot_resistance_rab() const;       //!< getter for _imag_pot_resistance._rab
  constexpr double imag_pot_resistance_rw() const;        //!< getter for _imag_pot_resistance._rw
  constexpr double imag_pot_resistance_r() const;         //!< getter for _imag_pot_resistance._r
  constexpr unsigned int imag_pot_resistance_tap() const; //!< getter for _imag_pot_resistance._tap
  constexpr bool imag_pot_resistance_sw() const;          //!< getter for _imag_pot_resistance._sw
  constexpr bool imag_pot_resistance_swA() const;         //!< getter for _imag_pot_resistance._swA
  constexpr double imag_pot_resistance_getRMax() const;

  inline constexpr double pot_current_rab(bool real) const{
    return real ? real_pot_current_rab() : imag_pot_current_rab();
  }
  inline constexpr double pot_current_r(bool real) const{
    return real ? real_pot_current_r() : imag_pot_current_r();
  }
  inline constexpr unsigned int pot_current_tap(bool real) const{
    return real ? real_pot_current_tap() : imag_pot_current_tap();
  }
  inline constexpr bool pot_current_sw(bool real) const{
    return real ? real_pot_current_sw() : imag_pot_current_sw();
  }
  inline constexpr double pot_resistance_rab(bool real) const{
    return real ? real_pot_resistance_rab() : imag_pot_resistance_rab();
  }
  inline constexpr double pot_resistance_r(bool real) const{
    return real ? real_pot_resistance_r() : imag_pot_resistance_r();
  }
  inline constexpr unsigned int pot_resistance_tap(bool real) const{
    return real ? real_pot_resistance_tap() : imag_pot_resistance_tap();
  }
  inline constexpr bool pot_resistance_sw(bool real) const{
    return real ? real_pot_resistance_sw() : imag_pot_resistance_sw();
  }
  //@}

  // --- setters ---
  /*! @name Setters */
  //@{
  int set_real_pot_current_rab(double val, bool updateTap); //!< setter for _real_pot_current._rab
  int set_real_pot_current_rw(double val, bool updateTap); //!< setter for _real_pot_current._rw
  int set_real_pot_current_r(double val); //!< setter for _real_pot_current._r
  constexpr int set_real_pot_current_tap(unsigned int val); //!< setter for _real_pot_current._tap
  constexpr void set_real_pot_current_sw(bool val); //!< setter for _real_pot_current._sw
  int set_real_pot_resistance_rab(double val, bool updateTap); //!< setter for _real_pot_resistance._rab
  int set_real_pot_resistance_rw(double val, bool updateTap); //!< setter for _real_pot_resistance._rw
  int set_real_pot_resistance_r(double val); //!< setter for _real_pot_resistance._r
  constexpr int set_real_pot_resistance_tap(unsigned int val); //!< setter for _real_pot_resistance._tap
  constexpr void set_real_pot_resistance_sw(bool val); //!< setter for _real_pot_resistance._sw

  int set_imag_pot_current_rab(double val, bool updateTap); //!< setter for _imag_pot_current._rab
  int set_imag_pot_current_rw(double val, bool updateTap); //!< setter for _imag_pot_current._rw
  int set_imag_pot_current_r(double val); //!< setter for _imag_pot_current._r
  constexpr int set_imag_pot_current_tap(unsigned int val); //!< setter for _imag_pot_current._tap
  constexpr void set_imag_pot_current_sw(bool val); //!< setter for _imag_pot_current._sw
  int set_imag_pot_resistance_rab(double val, bool updateTap); //!< setter for _imag_pot_resistance._rab
  int set_imag_pot_resistance_rw(double val, bool updateTap); //!< setter for _imag_pot_resistance._rw
  int set_imag_pot_resistance_r(double val); //!< setter for _imag_pot_resistance._r
  constexpr int set_imag_pot_resistance_tap(unsigned int val); //!< setter for _imag_pot_resistance._tap
  constexpr void set_imag_pot_resistance_sw(bool val); //!< setter for _imag_pot_resistance._sw

  inline constexpr int set_pot_current_tap(unsigned int val, bool real){
    return real ? set_real_pot_current_tap(val) : set_imag_pot_current_tap(val);
  }
  inline constexpr void set_pot_current_sw(bool val, bool real){
    return real ? set_real_pot_current_sw(val) : set_imag_pot_current_sw(val);
  }
  inline constexpr int set_pot_resistance_tap(unsigned int val, bool real){
    return real ? set_real_pot_resistance_tap(val) : set_imag_pot_resistance_tap(val);
  }
  inline constexpr void set_pot_resistance_sw(bool val, bool real){
    return real ? set_real_pot_resistance_sw(val) : set_imag_pot_resistance_sw(val);
  }
  //@}

  // -------------- Real part --------------
  double real_adc_offset_corr;
  double real_adc_gain_corr;
  double real_dac_offset_corr;
  double real_dac_gain_corr;
  bool real_sw_voltage{false};       //!< Switch to apply voltage to the node (normally open)
  bool real_sw_current{false};       //!< Switch to inject a current to the node
  bool real_sw_current_shunt{false}; //!< Calibration switch (normally open)
  bool real_sw_resistance{false};    //!< Switch to connect a resistance to GND
  // -------------- Imag part --------------
  double imag_adc_offset_corr;
  double imag_adc_gain_corr;
  double imag_dac_offset_corr;
  double imag_dac_gain_corr;
  bool imag_sw_voltage{false};       //!< Switch to apply voltage to the node (normally open)
  bool imag_sw_current{false};       //!< Switch to inject a current to the node
  bool imag_sw_current_shunt{false}; //!< Calibration switch (normally open)
  bool imag_sw_resistance{false};    //!< Switch to connect a resistance to GND

 private:

  // -------------- Real part --------------
  Potentiometer _real_pot_current;    //!< Potentiometer of the current source
  Potentiometer _real_pot_resistance; //!< Resistance between node and GND
  // -------------- Imag part --------------
  Potentiometer _imag_pot_current;    //!< Potentiometer of the current source
  Potentiometer _imag_pot_resistance; //!< Resistance between node and GND
};

constexpr Node::Node() :
    real_adc_offset_corr(NODE_ADC_OFFSET_CORR_NOMINAL), real_adc_gain_corr(NODE_ADC_GAIN_CORR_NOMINAL),
    real_dac_offset_corr(NODE_DAC_OFFSET_CORR_NOMINAL), real_dac_gain_corr(NODE_DAC_GAIN_CORR_NOMINAL),
    imag_adc_offset_corr(NODE_ADC_OFFSET_CORR_NOMINAL), imag_adc_gain_corr(NODE_ADC_GAIN_CORR_NOMINAL),
    imag_dac_offset_corr(NODE_DAC_OFFSET_CORR_NOMINAL), imag_dac_gain_corr(NODE_DAC_GAIN_CORR_NOMINAL),
    _real_pot_current(),
    _real_pot_resistance(),
    _imag_pot_current(),
    _imag_pot_resistance() {}

constexpr int Node::reset( bool complete ){
  int ans = 0;

  real_sw_voltage = false;
  real_sw_current = false;
  real_sw_current_shunt = false;
  real_sw_resistance = false;
  ans |= _real_pot_current.reset(complete);
  ans |= _real_pot_resistance.reset(complete);

  imag_sw_voltage = false;
  imag_sw_current = false;
  imag_sw_current_shunt = false;
  imag_sw_resistance = false;
  ans |= _imag_pot_current.reset(complete);
  ans |= _imag_pot_resistance.reset(complete);

  if (complete){
    real_adc_offset_corr = NODE_ADC_OFFSET_CORR_NOMINAL;
    real_adc_gain_corr = NODE_ADC_GAIN_CORR_NOMINAL;
    real_dac_offset_corr = NODE_DAC_OFFSET_CORR_NOMINAL;
    real_dac_gain_corr = NODE_DAC_GAIN_CORR_NOMINAL;

    imag_adc_offset_corr = NODE_ADC_OFFSET_CORR_NOMINAL;
    imag_adc_gain_corr = NODE_ADC_GAIN_CORR_NOMINAL;
    imag_dac_offset_corr = NODE_DAC_OFFSET_CORR_NOMINAL;
    imag_dac_gain_corr = NODE_DAC_GAIN_CORR_NOMINAL;
  }

  return ans;
}
constexpr double Node::real_pot_current_rab() const{ return _real_pot_current.rab(); }
constexpr double Node::real_pot_current_rw() const{ return _real_pot_current.rw(); }
constexpr double Node::real_pot_current_r() const{ return _real_pot_current.r(); }
constexpr unsigned int Node::real_pot_current_tap() const{return _real_pot_current.tap();}
constexpr bool Node::real_pot_current_sw() const{ return _real_pot_current.sw(); }
constexpr bool Node::real_pot_current_swA() const{ return _real_pot_current.swA(); }
constexpr double Node::real_pot_current_getRMax() const{ return _real_pot_current.getRMax(); }
constexpr double Node::real_pot_resistance_rab() const{ return _real_pot_resistance.rab(); }
constexpr double Node::real_pot_resistance_rw() const{ return _real_pot_resistance.rw(); }
constexpr double Node::real_pot_resistance_r() const{ return _real_pot_resistance.r(); }
constexpr unsigned int Node::real_pot_resistance_tap() const{ return _real_pot_resistance.tap(); }
constexpr bool Node::real_pot_resistance_sw() const{ return _real_pot_resistance.sw(); }
constexpr bool Node::real_pot_resistance_swA() const{ return _real_pot_resistance.swA(); }
constexpr double Node::real_pot_resistance_getRMax() const{ return _real_pot_resistance.getRMax(); }

constexpr bool Node::isCurrentRAchievable(double r) const{
  return _real_pot_current.isAchievable(r) && _imag_pot_current.isAchievable(r);
}

constexpr bool Node::isResistanceRAchievable(double r) const{
  return _real_pot_resistance.isAchievable(r) && _imag_pot_resistance.isAchievable(r);
}
constexpr double Node::imag_pot_current_rab() const{ return _imag_pot_current.rab(); }
constexpr double Node::imag_pot_current_rw() const{ return _imag_pot_current.rw(); }
constexpr double Node::imag_pot_current_r() const{ return _imag_pot_current.r(); }
constexpr unsigned int Node::imag_pot_current_tap() const{return _imag_pot_current.tap();}
constexpr bool Node::imag_pot_current_sw() const{ return _imag_pot_current.sw(); }
constexpr bool Node::imag_pot_current_swA() const{ return _imag_pot_current.swA(); }
constexpr double Node::imag_pot_current_getRMax() const{ return _imag_pot_current.getRMax(); }
constexpr double Node::imag_pot_resistance_rab() const{ return _imag_pot_resistance.rab(); }
constexpr double Node::imag_pot_resistance_rw() const{ return _imag_pot_resistance.rw(); }
constexpr double Node::imag_pot_resistance_r() const{ return _imag_pot_resistance.r(); }
constexpr unsigned int Node::imag_pot_resistance_tap() const{ return _imag_pot_resistance.tap(); }
constexpr bool Node::imag_pot_resistance_sw() const{ return _imag_pot_resistance.sw(); }
constexpr bool Node::imag_pot_resistance_swA() const{ return _imag_pot_resistance.swA(); }
constexpr double Node::imag_pot_resistance_getRMax() const{ return _imag_pot_resistance.getRMax(); }
constexpr int Node::set_real_pot_current_tap(unsigned int val){ return _real_pot_current.set_tap(val); }
constexpr void Node::set_real_pot_current_sw(bool val){ _real_pot_current.set_sw(val); }
constexpr int Node::set_real_pot_resistance_tap(unsigned int val){ return _real_pot_resistance.set_tap(val); }
constexpr void Node::set_real_pot_resistance_sw(bool val){ _real_pot_resistance.set_sw(val); }
constexpr int Node::set_imag_pot_current_tap(unsigned int val){ return _imag_pot_current.set_tap(val); }
constexpr void Node::set_imag_pot_current_sw(bool val){ _imag_pot_current.set_sw(val); }
constexpr int Node::set_imag_pot_resistance_tap(unsigned int val){ return _imag_pot_resistance.set_tap(val); }
constexpr void Node::set_imag_pot_resistance_sw(bool val){ _imag_pot_resistance.set_sw(val); }

} // end of namespace elabtsaot

#endif // NODE_H
