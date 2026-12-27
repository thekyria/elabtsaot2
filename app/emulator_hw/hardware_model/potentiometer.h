/*!
\file potentiometer.h
\brief Definition file for class Potentiometer

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef POTENTIOMETER_H
#define POTENTIOMETER_H

#include <array>
#include <cmath>

constexpr auto POTENTIOMETER_SWA = false; //!< Default status of the terminal A pin switch
constexpr auto POTENTIOMETER_RAB = 10000; //!< Resistance from A to B terminal [Ohm]
constexpr auto POTENTIOMETER_RW = 75; //!< Resistance of the wiper [Ohm]
constexpr auto POTENTIOMETER_RESOLUTION = 8; //!< Resolution [bits]
constexpr auto POTENTIOMETER_DEFTAPVALUE = 128; //!< Default tap value

namespace elabtsaot{

//! Class representing a potentiometer
/*!
  Potentiometer description based on Microchip MCP4351 (see datasheet)
  On our design terminal A is short circuited to wiper terminal W
  So the status of the internal terminal A pin switch determines the
  configuration of the potentiometer circuit:
  With _swA = true (switch closed):

               rab
    -------\/\/\/\/\/\/\/\-----
         (1-n)rab  .  n*rab
                  / \
            rw     |              Resulting in r = rw//(1-n)rab + n*rab
    -----\/\/\/\----                     where n = tap/tap_max


  With _swA = false (switch open):

               rab
    --]  [-\/\/\/\/\/\/\/\-----
                   .  n*rab
                  / \
            rw     |              Resulting in r = rw + n*rab
    -----\/\/\/\----                     where n = tap/tap_max

  rw the wiper resistance, rab resistance from terminals A to B

  Practically, after instantiation the only variable element of the
  potentiometer is the tap setting, an so indirectly the resulting resistance.
  There are 257 allowable tap settings [0, 256].

  The datasheet precision of the resistor is +- 20%; for Rab it is: Typ: 10 kOhm

  In order to compensate for manufacturing discrepancies a calibration procedure
  can determine the rab resistor and the rw resistor.

  \warning This class is part of the emulator_hw classes that provide a software
  representation of the hardware emulator developed at ELAB. As such, changes in
  hardware are reflected in the software classes. For more information on the
  hardware of the project contact: guillaume dot lanz at epfl dot ch (hw team
  leader)

  \author thekyria
  \date January 2012
*/
class Potentiometer{

 public:

  //! Constructor - members instantiated to default values
  constexpr Potentiometer();
  //! Constructor - potentiometer instantiated according to resistance argument
  explicit Potentiometer(double r);
  //! Constructor - potentiometer instantiated according to tap setting argument
  explicit constexpr Potentiometer(unsigned int tap);

  // --- functions ---
  //! Outputs member values to std::cout
  void display() const;
  //! Potentiometer switch closed and tap setting reset to
  //! POTENTIOMETER_DEFTAPVALUE. If the 'complete' flag is set then _rab is
  //! reset back to its default value POTENTIOMETER_RAB
  constexpr int reset(bool complete);

  // --- "setters" ---
  //! Sets the _rab resistor
  /*!
    The rab resistance coincides the maximum achievable resistance of the
    potentiometer. This function is normally used after calibration.
    \param rab the new rab resistance of the potentiometer to take into account
               during calculations
    \param updateTap when set then the tap setting is updated accordingly in
                     order to preserve the resistance value _r of the
                     potentiometer, before and after calibration
  */
  int set_rab(double rab, bool updateTap);
  int set_rw(double rw, bool updateTap);
  //! Sets tap value implicitly, to match a required resistance
  /*!
    \param r resistance to match
    \param p_rMismatch pointer to output argument that stores the mismatch
                       between the resistance value asked for and the closest
                       one achieved by a valid tap setting
    \param force when set then the tap of the potentiometer is set to a value
                 that tries to match the asked for resistance 'r' as much as
                 possible. This means that if an 'r' greater than the max.
                 achievable resistance _rab is asked for, then the tap will
                 saturate to max (trying to get as close to asked for 'r' as
                 possible.

    \return Int exit code; 0 if ok.

    \warning A non-zero value is returned when the asked for resistance 'r' is
             out of limits. In the latter case, if the 'force' flag is set, then
             the tap value is changed as explained here bove. STILL though a
             non-zero exit code is returned!
  */
  int set_r(double r, double* p_rMismatch = nullptr, bool force = true);
  //! Sets tap value explicitly
  constexpr int set_tap(unsigned int tap);
  //! Sets status of the internal switch of the potentiometer
  constexpr void set_sw(bool status);

  /*! \name Getters
    Getters of private members of the class
  */
  //@{
  // --- getters ---
  constexpr double rab() const;              //!< getter for _rab
  constexpr double rw() const;               //!< getter for _rw
  constexpr double r() const;                //!< getter for _r
  constexpr unsigned int tap() const;        //!< getter for _tap
  constexpr unsigned int tap_max() const;    //!< getter for _tap_max
  constexpr bool sw() const;                 //!< getter for _sw
  constexpr bool swA() const;                //!< getter for _swA
  constexpr double getRMin() const;          //!< returns the minimum achievable r
  constexpr double getRMax() const;          //!< returns the maximum achievable r
  constexpr bool isAchievable(double r) const; //!< whether set_r() can set r
  //@}

  //! Static calculator function; returns the equivalent resistance of two
  //! parallel resistors
  /*!
    \param r1 resistance of the first resistor in parallel in Ohms
    \param r2 resistance of the second resistor in parallel in Ohms
    \return resistance of the parallel combination of r1 & r2
  */
  static constexpr double parallel_r( double r1 , double r2 );
  //! Static calculator function; returns resulting resistance of the
  //! potentiometer for the given tap setting
  /*!
    \param tap tap setting of the potentiometer
    \param rab resistance of the A-B resistor of the potenetiometer in Ohms
    \param rw resistance of the wiper of the potenetiometer in Ohms
    \param resolution resolution of the potentiometer in bits; from which
           tap_max is calculated as 2^resolution (including the last value)
    \return negative value if arguments invalid
  */
  static constexpr double r_from_tap(unsigned int tap,
                           double rab = POTENTIOMETER_RAB,
                           double rw = POTENTIOMETER_RW,
                           bool swA = POTENTIOMETER_SWA,
                           unsigned int resolution = POTENTIOMETER_RESOLUTION);
  //! Static calculator function; returns required tap setting of the
  //! potentiometer in order to get the given resistance
  /*!
    \param r resistance required from he potentiometer - to be matched by tap
           setting
    \param rab resistance of the A-B resistor of the potenetiometer in Ohms
    \param rw resistance of the wiper of the potentiometer in Ohms
    \param resolution resolution of the potentiometer in bits; from which
           tap_max is calculated as 2^resolution (including the last value)
    \return negative value if arguments invalid
  */
  static int tap_from_r( double r,
                         double rab = POTENTIOMETER_RAB,
                         double rw = POTENTIOMETER_RW,
                         bool swA = POTENTIOMETER_SWA,
                         unsigned int resolution = POTENTIOMETER_RESOLUTION );

 private:

  //! Resistance of the resistor network between terminals A and B
  double _rab;                            // Resistance of the resistor network
                                          // between terminals A and B
  //! Resistance of the wiper
  double _rw;                             // Resistance of the wiper
  //! Resistance of the potentiometer [Ohm]
  double _r{};                              // Resistance of the potentiom. [Ohm]
  //! Current tap value of the potentiometer; allowed values [0, _tap_max]
  unsigned int _tap{};                      // Tap value of the potentiometer
  //! Maximum allowable tap value
  unsigned int _tap_max;                  // Maximum tap value
  //! Internal switch; closed if true
  bool _sw;                               // Internal "switch"
  //! Terminal A pin switch; closed if true
  bool _swA;
  //! Array containing the trend of rw values vs tap setting
  static std::array<double, 257> const _rw_trend;

};

constexpr Potentiometer::Potentiometer() :
    _rab(POTENTIOMETER_RAB), _rw(POTENTIOMETER_RW),
    _tap_max(1U << POTENTIOMETER_RESOLUTION),
    _sw(true), _swA(POTENTIOMETER_SWA){
  set_tap( POTENTIOMETER_DEFTAPVALUE );
}

constexpr Potentiometer::Potentiometer(unsigned int tap) :
    _rab(POTENTIOMETER_RAB), _rw(POTENTIOMETER_RW),
    _tap_max(1U << POTENTIOMETER_RESOLUTION),
    _sw(true), _swA(POTENTIOMETER_SWA){
  set_tap( tap );
}

constexpr int Potentiometer::reset( bool complete ){
  _sw = false;
  if ( complete ){
    _rab = POTENTIOMETER_RAB;
    _rw = POTENTIOMETER_RW;
    _swA = POTENTIOMETER_SWA;
  }
  return set_tap(POTENTIOMETER_DEFTAPVALUE);
}

constexpr int Potentiometer::set_tap(unsigned int tap){
  if (tap > _tap_max){
    // Invalid tap value!
    return 1;
  } else{
    _tap = tap;
    _r = r_from_tap( _tap, _rab, _rw, _swA );
    return 0;
  }
}
constexpr void Potentiometer::set_sw(bool status){ _sw = status; }
constexpr double Potentiometer::rab() const{ return _rab; }
constexpr double Potentiometer::rw() const{ return _rw; }
constexpr double Potentiometer::r() const{ return _r; }
constexpr unsigned int Potentiometer::tap() const{ return _tap; }
constexpr unsigned int Potentiometer::tap_max() const{ return _tap_max; }
constexpr bool Potentiometer::sw() const{ return _sw; }
constexpr bool Potentiometer::swA() const{ return _swA; }

constexpr double Potentiometer::getRMin() const{
  double const rmin = _swA ? parallel_r(_rw,_rab) : _rw;
  return rmin;
}

constexpr double Potentiometer::getRMax() const{
  double const rmax = _swA ? _rab : _rw+_rab;
  return rmax;
}

constexpr bool Potentiometer::isAchievable(double r) const{
  return r > getRMin() && r < getRMax();
}
constexpr double Potentiometer::parallel_r(double r1, double r2){ return r1*r2/(r1+r2); }

constexpr double Potentiometer::r_from_tap( unsigned int tap, double rab, double rw, bool swA, unsigned int resolution ) {

  unsigned int const tap_max = 1U << resolution;

  if (tap > tap_max)
    // Invalid tap value! So return a negative value;
    return -1.0;

  double r = NAN;
  if ( swA ){
    r =   ( rab * static_cast<double>(tap)/static_cast<double>(tap_max) )
        + parallel_r( rw, rab*( 1.0 - static_cast<double>(tap) /
                                      static_cast<double>(tap_max)  ) );
  } else{
    r = rw + ( rab * static_cast<double>(tap)/static_cast<double>(tap_max) );
  }
  return r;
}

} // end of namespace elabtsaot

#endif // POTENTIOMETER_H
