/*!
\file auxiliary.h
\brief Header file containing inline definitions of useful utility functions

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef AUXILIARY_H
#define AUXILIARY_H

#include <array> // std::array
#include <vector> // std::vector
#include <string> // std::string
#include <sstream> // std::stringstream
#include <cstring> // std::memcpy
#include <iostream> // std::cout, std::endl, std::right, std::hex, std::dec
#include <cmath> // std::floor, std::ceil
#include <ctime> // std::time
#include <boost/mpl/if.hpp>
#include <boost/type_traits/is_floating_point.hpp>
#include <chrono> // std::chrono::steady_clock
#include <stdint.h>
#include <boost/random/mersenne_twister.hpp>
#include <boost/random/uniform_int.hpp>
#include <boost/random/uniform_real.hpp>
#include <boost/random/variate_generator.hpp>
#include <memory>
#include <limits> // std::numeric_limits

class QLayout;


namespace elabtsaot::auxiliary{

// ----- Functions implemented in auxiliary.cpp -----
/*! Logger for a vector (to output stream)
  Pretty prints the vector argument to the specified output stream

  \param vec vector to be pretty printed
  \param indexOffset index that will be printed for element vec[0]; that is
                     vec[0] will be printed out as: [indexOffset]: vec[0]
  \param mode mode accepts the following strings:
               - "none" default behaviour
               - "dec" decimal representation after 32bit binary word
               - "hex" hexadecimal representation after 32bit binary word
               - "both" both of the above
  \param str output stream

  \return integer exit code; 0 when successful */
int log_vector( std::vector<uint32_t> const& vec,
                int indexOffset,
                std::string const& mode,
                std::ostream& ostr );
/*! Logger for a vector (to file)
  Pretty prints the vector argument to the specified output file

  \param vec vector to be pretty printed
  \param indexOffset index that will be printed for element vec[0]; that is
                     vec[0] will be printed out as: [indexOffset]: vec[0]
  \param mode mode accepts the following strings:
               - "none" default behaviour
               - "dec" decimal representation after 32bit binary word
               - "hex" hexadecimal representation after 32bit binary word
               - "both" both of the above
  \param fname string with the filename of the file to be created where the
               configuration is to be written to

  \return integer exit code; 0 when successful */
int log_vector( std::vector<uint32_t> const& vec,
                int indexOffset,
                std::string const& mode,
                std::string const& fname);
//! Clears a Qt layout (QLayout) from all its contents
void clearQLayout(QLayout* layout);

// ----- Functions implemented with templates -----
//! Random number generator
template<typename T_>
T_ getRandom(T_ min, T_ max) {
  typedef typename boost::mpl::if_<
    boost::is_floating_point<T_>, // if we have a floating point type
    boost::uniform_real<>,        // use this, or
    boost::uniform_int<>          // else use this one
  >::type distro_type;

  boost::mt19937 seed( static_cast<unsigned int>(std::time(nullptr)) );
  distro_type const dist(min,max);
  boost::variate_generator<boost::mt19937&, distro_type > random(seed,dist);
  return random();
}

//! Converts the std::string representation of the input argument T t
/*! Internally based on std::stringstream::operator<< */
template<class T_>
std::string to_string(T_ const& t) {
  std::stringstream ss;
  ss << t;
  return ss.str();
}

template<class E, class T, class VE>
std::basic_ostream<E,T>& operator<<(std::basic_ostream<E,T>& os, std::vector<VE> const& v) {
  size_t const size = v.size();
  std::basic_ostringstream<E, T, std::allocator<E> > s;
  s.flags (os.flags());
  s.imbue (os.getloc());
  s.precision (os.precision());
  s << '[' << size << "](";
  if (size > 0)
    s << v.at(0);
  for (size_t i = 1; i < size; ++ i)
    s << ',' << v.at(i);
  s << ')';
  return os << s.str().c_str ();
}

//! Keeps the GUI responsive during long computations by processing pending
//! window events (implemented in auxiliary.cpp)
void stayAlive();

// ----- Functions implemented inline -----
//! Busy-waits for the given number of microseconds
inline void sleep(int microseconds) {
  std::chrono::steady_clock::time_point const stop =
      std::chrono::steady_clock::now() + std::chrono::microseconds(microseconds);
  while (std::chrono::steady_clock::now() < stop) {}
}

/*! Mask of the n lowest bits, such as lowBits<uint32_t>(12) == 0xFFF.
  Evaluated at compile time only (consteval): a mask that does not fit T
  does not compile. */
template<class T>
consteval T lowBits(unsigned int n){
  if (n > static_cast<unsigned int>(std::numeric_limits<T>::digits))
    throw "lowBits: more bits than the type has";
  return static_cast<T>((1ULL << n) - 1);
}

/*! Returns a string binary representation of a decimal number
  \param n decimal number to be converted to a binary string representation
  \return std::string binary representation of the decimal input argument */
inline std::string dec2bin(unsigned int n){
  std::string result(1, static_cast<char>('0' + (n & 1)));
  while (n >>= 1)
    result.insert(result.begin(), static_cast<char>('0' + (n & 1)));
  return result;
}

/*! Symmetric rounding function;
  That's how the C99 round function works (rounding halfway numbers always away
  from zero).  e.g. The function will round -0.5 down to -1.0.
  You can also use floor(n + 0.5). It will round halfway numbers such as -0.5
  up to 0.0. */
inline double round(double r) {
  return (r > 0.0) ? floor(r + 0.5) : ceil(r - 0.5);
}

/*! Count decimals to first non zero digit
  e.g. countToFirstDecimal(0.002) -> 3
       countToFirstDecimal(0.0052) -> 3
       countToFirstDecimal(-1.102) -> 1 */
inline int countToFirstDecimal(double num){
  int count(0);
  num = std::abs(num);
  num -= round(num);
  while ( num < 1.0 ){
    num *= 10.0;
    ++count;
  }
  return count;
}

//! SHA1 message digest: 5 unsigned ints
using SHA1Digest = std::array<unsigned int, 5>;

/*! Convert SHA1 message digest array to std::string
  \param sha1_digest SHA1 message digest of 5 unsigned ints
  \return std::string containing the 5 unsigned integers of the SHA1 message
          digest in human readable form */
inline std::string SHA1toStr( SHA1Digest const& sha1_digest ){

  std::stringstream ss;
  std::ios::fmtflags flags{};

  flags = ss.setf(std::ios::hex|std::ios::uppercase,std::ios::basefield);
  ss.setf(std::ios::uppercase);

  for(unsigned int const word : sha1_digest)
    ss << word << ' ';
  ss << std::endl;

  ss.setf(flags);

  return ss.str();
}

/*! SHA-1 message digest of a string, in the form of SHA1toStr: the five
  32-bit words in upper-case hexadecimal, without leading zeros, each followed
  by a space, then a new line. Results files (.res) store it in this form. */
std::string sha1Digest( std::string const& input );

} // end of namespace elabtsaot::auxiliary

#endif // AUXILIARY_H
