
#include "dac.h"
using namespace elabtsaot;

#include "auxiliary.h"

int DAC::reset(bool tapwise, bool complete){

  int ans = 0;
  if (tapwise)
    ans = set_tap(_tap_original);
  else
    ans = set_out(_out_original);

  if (complete){
    _out_min = _out_min_original;
    _out_max = _out_max_original;
  }

  return ans;
}

// Setters
int DAC::set_out(double out, double* p_mismatch, bool force){

  // Out value asked for is below the minimum DAC achievable value
  if (out<_out_min){
    if (force){
      set_tap(0);
      if (p_mismatch) *p_mismatch = _out - out;
      return 0;
    } else {
      return 1;
    }
  }

  // Out value asked for is above the maximum DAC achievable value
  double const out_max = _out_min + (_out_max-_out_min) * static_cast<double>(_tap_max) / static_cast<double>(_tap_max+1);
  if (out>out_max){
    if (force){
      set_tap(_tap_max);
      if (p_mismatch) *p_mismatch = _out - out;
      return 0;
    } else {
      return 2;
    }
  }

  // Out value asked for is within the limits of the DAC
  double const tapd = (out - _out_min) / (_out_max - _out_min) * static_cast<double>(_tap_max+1) ;
  auto tap = static_cast<unsigned int>(auxiliary::round(tapd));
  int const ans = set_tap(tap);
  if (ans) return 1;
  if (p_mismatch) *p_mismatch = _out - out;

  return 0;
}

int DAC::set_out_max( double out_max, bool updateTap ){
  _out_max = out_max;
  if (updateTap)
    return set_out(_out);
  else
    return set_tap(_tap);
  return 0;
}
