/*!
\file dac.h

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef DAC_H
#define DAC_H

constexpr auto DAC_DEF_RESOLUTION = 16;
constexpr auto DAC_DEF_OUTMIN = 0.0;
constexpr auto DAC_DEF_OUTMAX = 5.0;
constexpr auto DAC_DEF_TAP = 1 << (DAC_DEF_RESOLUTION-1);

namespace elabtsaot{

class DAC{

 public:

  constexpr DAC(unsigned int tap, unsigned int resolution, double out_min, double out_max);
  int reset( bool tapwise, bool complete);

  // Setters
  int set_out(double val, double* p_mismatch = nullptr, bool force = true);
  constexpr int set_tap(unsigned int val);
  int set_out_max(double val, bool updateTap);

  // Getters
  constexpr double out() const;
  constexpr unsigned int tap() const;
  constexpr double out_min() const;
  constexpr double out_max() const;
  constexpr unsigned int tap_max() const;

 private:

  double _out{};
  double _out_original;
  unsigned int _tap{};
  unsigned int _tap_original;
  unsigned int _resolution;
  double _out_min;
  double _out_min_original;
  double _out_max;
  double _out_max_original;
  unsigned int _tap_max;

};

constexpr DAC::DAC(unsigned int tap, unsigned int resolution, double out_min, double out_max) :
    _resolution(resolution),
    _out_min(out_min), _out_min_original(out_min),
    _out_max(out_max), _out_max_original(out_max),
    _tap_max((1U << resolution) - 1) {
  set_tap(tap); // sets _tap, _out
  _tap_original = _tap;
  _out_original = _out;
}

constexpr int DAC::set_tap(unsigned int val){
  if (val>_tap_max) return 1;
  _tap = val;
  _out = _out_min + (_out_max - _out_min) * static_cast<double>(_tap) / static_cast<double>(_tap_max+1);
  return 0;
}
constexpr double DAC::out() const{ return _out; }
constexpr unsigned int DAC::tap() const{ return _tap; }
constexpr double DAC::out_min() const{ return _out_min; }
constexpr double DAC::out_max() const{ return _out_max; }
constexpr unsigned int DAC::tap_max() const{ return _tap_max; }

} // end of namespace elabtsaot

#endif // DAC_H
