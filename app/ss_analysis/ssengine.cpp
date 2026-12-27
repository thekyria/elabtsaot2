
#include "ssengine.h"

#include <utility>
#include <boost/numeric/ublas/matrix.hpp>
#include <boost/numeric/ublas/vector.hpp>
#include <string>

using namespace elabtsaot;

using namespace ublas;
#include "ssutils.h"
#include "powersystem.h"

SSEngine::SSEngine( std::string description, Logger* log ) :
  _ssDescription(std::move(description)), _ssLog(log){}

std::string SSEngine::SSDescription() const{ return _ssDescription; }
void SSEngine::setLogger(Logger* log){ _ssLog = log; }

int SSEngine::solvePowerFlow(Powersystem& pws) const{

  // Solve power flow problem proper
  vector<complex> V;
  int const ans = do_solvePowerFlow(pws,V);
  if (ans) return ans ;

  // Update power system according to the solution
  matrix<complex,column_major> Y;
  ssutils::buildY(pws,Y);
  ssutils::updatePowersystem(pws,Y,V);
  return 0;
}
