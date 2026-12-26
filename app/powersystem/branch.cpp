
#include "branch.h"
using namespace elabtsaot;

using std::string;
#include <sstream>
#include <string>
using std::stringstream;

Branch::Branch() = default;


string Branch::serialize() const{
  stringstream ss;
  ss << extId << " ";
  ss << status << " ";
  ss << fromBusExtId << " ";
  ss << toBusExtId << " ";
  ss << R << " ";
  ss << X << " ";
  ss << Bfrom << " ";
  ss << Bto << " ";
  ss << Gfrom << " ";
  ss << Gto << " ";
  ss << Xratio << " ";
  ss << Xshift << " ";
  return ss.str();
}
