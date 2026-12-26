
#ifndef MOTEURRENARD_H
#define MOTEURRENARD_H

#include "ssengine.h"
#include "powersystem.h"
#include <boost/numeric/ublas/vector.hpp>
#include <cstddef>

namespace elabtsaot{

class MoteurRenard : public SSEngine {

 public:

  MoteurRenard(Logger* log = nullptr);
  ~MoteurRenard() override = default;

private:

  int do_solvePowerFlow(Powersystem const& pws, ublas::vector<complex>& V) const override;
  void _getOptions(bool& flatStart, double& tolerance, size_t& maxIterCount) const;
};

} // end of namespace elabtsaot

#endif // MOTEURRENARD_H
