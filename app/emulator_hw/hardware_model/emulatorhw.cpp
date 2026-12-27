
#include "emulatorhw.h"
using namespace elabtsaot;

#include <limits>
#include <cstddef>
using std::numeric_limits;

int EmulatorHw::init(size_t sliceCount){

  // init slices
  sliceSet.clear();
  for (size_t k=0; k!=sliceCount; ++k)
    sliceSet.emplace_back();

  int exitCode(0);
  for (size_t k=0; k!=sliceSet.size(); ++k)
    exitCode |= sliceSet[k].reset(static_cast<int>(k), true);
  return exitCode;
}

int EmulatorHw::reset( bool complete ){
  // init slices
  int ans = 0;
  for (auto& k : sliceSet)
    ans |= k.reset(complete);
  return ans;
}

int EmulatorHw::calibrate(EmulatorHw const& cal){
  if (cal.sliceSet.size() != sliceSet.size())
    return 1;
  for (size_t k=0; k!=sliceSet.size(); ++k){
    size_t rows = 0, cols = 0, calRows = 0, calCols = 0;
    sliceSet[k].ana.size(rows, cols);
    cal.sliceSet[k].ana.size(calRows, calCols);
    if (calRows != rows || calCols != cols)
      return 2;
  }
  for (size_t k=0; k!=sliceSet.size(); ++k)
    sliceSet[k].ana.calibrate(cal.sliceSet[k].ana);
  return 0;
}

double EmulatorHw::getMinMaxAchievableR() const{
  double minMaxR = numeric_limits<double>::max();
  for (auto const& k : sliceSet){
    if ( k.ana.getMinMaxAchievableR() < minMaxR )
      minMaxR = k.ana.getMinMaxAchievableR();
  }
  return minMaxR;
}

size_t EmulatorHw::getEmbrCount() const{
  size_t ans = 0;
  for (auto const& k : sliceSet)
    ans += k.ana.getEmbrCount();
  return ans;
}
