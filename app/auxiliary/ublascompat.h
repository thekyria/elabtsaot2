/*!
\file ublascompat.h
\brief Hides Boost uBLAS's use of the deprecated std::iterator from Clang

Boost uBLAS derives its iterators from std::iterator, deprecated since C++17.
Clang warns about it (-Wdeprecated-declarations) where the iterator templates
are instantiated, although the use is inside the Boost header; GCC does not.
The CMake build force-includes this header first in every Clang compile, so
that uBLAS's iterator header is first read here with the warning off. The
warning stays on for everything else, the project's own code included.
*/

#ifndef UBLASCOMPAT_H
#define UBLASCOMPAT_H

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#include <boost/numeric/ublas/detail/iterator.hpp>
#pragma clang diagnostic pop
#endif

#endif // UBLASCOMPAT_H
