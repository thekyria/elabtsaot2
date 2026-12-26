#ifndef MOTEURLAPACK_H
#define MOTEURLAPACK_H

#include "ssengine.h"
#include "powersystem.h"
#include <boost/numeric/ublas/vector.hpp>

namespace elabtsaot{

class MoteurLapack : public SSEngine {

 public:

  MoteurLapack(Logger* log = nullptr);
  ~MoteurLapack() override = default;

private:

  int do_solvePowerFlow(Powersystem const& pws, ublas::vector<complex>& V) const override;
  void _getOptions(bool& flatStart, double& tolerance,
                   int& maxIterCount, int& method) const;
};

} // end of namespace elabtsaot

#endif // MOTEURLAPACK_H
