
#include "tdresultsidentifier.h"
using namespace elabtsaot;

#include "auxiliary.h"
#include <string>

using std::string;

string TDResultIdentifier::defaultName( TDResultIdentifier tdri ){

  char const* name = "";
  int units = 0;
  if (isValid( tdri.elementType, tdri.variable, &name, &units ) )
    if ( tdri.elementType != TDRESULTS_OTHER )
      return (string(name) + " " + auxiliary::to_string( tdri.extId ));
    else
      return name;
  else
    return "";
}
