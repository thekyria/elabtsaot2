
#ifndef SSENGINE_H
#define SSENGINE_H

#include "propertyholder.h"
#include "powersystem.h"

#include <boost/numeric/ublas/vector.hpp>
namespace ublas = boost::numeric::ublas;

#include <complex>
#include <string>
using complex = std::complex<double>;

namespace elabtsaot{

class Logger;

class SSEngine : public PropertyHolder {
 public:
  SSEngine(std::string description, Logger* log);
  ~SSEngine() override = default;
  std::string SSDescription() const;
  void setLogger(Logger* log);
  int solvePowerFlow(Powersystem& pws) const;

 private:
  std::string _ssDescription;
  Logger* _ssLog;

  virtual int do_solvePowerFlow(Powersystem const& pws, ublas::vector<complex>& V) const = 0;
};

} // end of namespace elabtsaot

#endif // SSENGINE_H
