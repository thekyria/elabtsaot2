
#include "generator.h"
using namespace elabtsaot;

using std::string;
using std::complex;
#include <sstream>
#include <complex>
#include <cstdlib>
#include <string>
using std::stringstream;

Generator::Generator() :
  name("defgen"), Vss(complex<double>(1,0)) {}

string Generator::serialize() const{

  stringstream ss;

  ss << extId << " ";
  ss << status << " ";
  ss << "name:" << name << ":name ";
  ss << busExtId << " ";

  ss << Pgen << " ";
  ss << Qgen << " ";
  ss << Vss << " ";

  ss << model << " ";
  ss << xl << " ";
  ss << ra << " ";
  ss << xd << " ";
  ss << xd_1 << " ";
  ss << xd_2 << " ";
  ss << Td0_1 << " ";
  ss << Td0_2 << " ";
  ss << xq << " ";
  ss << xq_1 << " ";
  ss << xq_2 << " ";
  ss << Tq0_1 << " ";
  ss << Tq0_2 << " ";
  ss << M << " ";
  ss << D << " ";

  ss << _ess << " ";
  ss << _deltass << " ";

  return ss.str();
}

void Generator::updateVariables(){
  complex<double> const I = conj(complex<double>(Pgen,Qgen)/Vss);
  complex<double> const Z(ra,xd_1);
  complex<double> const E = Vss + I*Z;
  _ess = abs(E);
  _deltass = arg(E);
}

double Generator::Ess() const{return _ess;}
double Generator::deltass() const{return _deltass;}
