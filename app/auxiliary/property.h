
#ifndef PROPERTY_H
#define PROPERTY_H

#include <boost/any.hpp>
#include <utility>

namespace elabtsaot{

struct property {
    property() : key(0) {}
    property(int key_, boost::any value_) : key(key_), value(std::move(value_)) {}

    int key;
    boost::any value;
};

} // end of namespace elabtsaot

#endif // PROPERTY_H
