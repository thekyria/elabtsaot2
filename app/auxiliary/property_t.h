
#ifndef PROPERTY_T_H
#define PROPERTY_T_H

#include <boost/any.hpp>

#include <string>
#include <utility>

namespace elabtsaot{

enum property_tDataTypes{
  PROPERTYT_DTYPE_INT,
  PROPERTYT_DTYPE_DOUBLE,
  PROPERTYT_DTYPE_BOOL
};

struct property_type {
    property_type() = default;
    property_type(int key_,
                  std::string  name_,
                  std::string  description_,
                  int dataType_,
                  boost::any  defaultValue_,
                  boost::any  minValue_,
                  boost::any  maxValue_ ) :
        key(key_),
        name(std::move(name_)),
        description(std::move(description_)),
        dataType(dataType_),
        defaultValue(std::move(defaultValue_)),
        minValue(std::move(minValue_)),
        maxValue(std::move(maxValue_)) {}

    int key{};
    std::string name;
    std::string description;
    int dataType{};
    boost::any defaultValue;
    boost::any minValue;
    boost::any maxValue;
};

class compare_property_type { // simple comparison function
   public:
      bool operator()(property_type const& x, property_type const& y) const {
        return (x.key-y.key)>0;
//        return (x-y)>0; // for int it would return x>y
      }
};

} // end of namespace elabtsaot

#endif // PROPERTY_T_H
