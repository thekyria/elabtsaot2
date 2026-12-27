/*!
\file precision_timer.h
\brief Definition file for class PrecisionTimer

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef PRECISIONTIMER_H
#define PRECISIONTIMER_H

#include <chrono> // std::chrono::steady_clock
#include <iostream>
#include <sstream>

namespace elabtsaot{

//! Precision time class
/*!
  Class implementing a precision timer.

  Example of use:
    PrecisionTimer timer;
    timer.Start();
    cout << "1: " << timer.Stop() << endl;
    timer.Start();

  \author thekyria
*/
class PrecisionTimer {
 public:
  PrecisionTimer() : lStart(std::chrono::steady_clock::now()) {}
  inline void Start() { lStart = std::chrono::steady_clock::now(); }
  //! Stops the counter and returns the result in seconds
  /*! \return seconds elapsed from last PrecisionTimer::Start() to this stop */
  inline double Stop() const {
    return std::chrono::duration<double>(
             std::chrono::steady_clock::now() - lStart ).count();
  }
 private:
  std::chrono::steady_clock::time_point lStart;
};

//! Prints the time from its construction to the end of its scope
/*!
  Prints " <seconds>s wall" to std::cout when it goes out of scope, whichever
  way the scope is left.

  Example of use:
    int solve() {
      ScopedTimer t;
      ...
    }
*/
class ScopedTimer {
 public:
  ScopedTimer() = default;
  ScopedTimer(ScopedTimer const&) = delete;
  ScopedTimer& operator=(ScopedTimer const&) = delete;
  ScopedTimer(ScopedTimer&&) = delete;
  ScopedTimer& operator=(ScopedTimer&&) = delete;
  ~ScopedTimer() {
    std::ostringstream ss;
    ss.setf(std::ios::fixed);
    ss.precision(6);
    ss << ' ' << _timer.Stop() << "s wall\n";
    std::cout << ss.str();
  }
 private:
  PrecisionTimer _timer;
};

} // end of namespace elabtsaot

#endif // PRECISIONTIMER_H
