/*!
\file qwtcompat.h
\brief Small compatibility layer between Qwt versions

Qwt 6.2 turned QwtPointArrayData into a class template. The code here only
uses it with double samples, so CurveArrayData names the right type for the
Qwt version being built against.
*/

#ifndef QWTCOMPAT_H
#define QWTCOMPAT_H

#include <qwt_global.h>
#include <qwt_point_data.h>

namespace elabtsaot {

#if QWT_VERSION >= 0x060200
typedef QwtPointArrayData<double> CurveArrayData;
#else
using CurveArrayData = QwtPointArrayData;
#endif

} // end of namespace elabtsaot

#endif // QWTCOMPAT_H
