
#include "bus.h"
using namespace elabtsaot;

using std::string;
#include <sstream>
#include <string>
using std::stringstream;

Bus::Bus() :
  name("defbus") {}

string Bus::serialize() const{
  stringstream ss;
  ss << extId << " ";
  ss << "_name:" << name << ":_name ";
  ss << Gsh << " ";
  ss << Bsh << " ";
  ss << baseKV << " ";
  ss << V << " ";
  ss << theta << " ";
  ss << P << " ";
  ss << Q << " ";
  return ss.str();
}
