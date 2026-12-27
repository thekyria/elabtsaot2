
#include "load.h"
using namespace elabtsaot;

using std::string;
#include <sstream>
#include <string>
using std::stringstream;

string Load::serialize() const{
  stringstream ss;
  ss << extId << " ";
  ss << busExtId << " ";
  ss << Pdemand << " ";
  ss << Qdemand << " ";
  ss << Vss << " ";
  ss << Vexpa << " ";
  ss << Vexpb << " ";
  ss << kpf << " ";
  ss << kqf << " ";
  return ss.str();
}
