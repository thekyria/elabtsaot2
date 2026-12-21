/*!
\file qtcompat.h
\brief Small compatibility layer between Qt 5 and Qt 6

Qt 6 deprecates QMouseEvent::localPos() and QVariant::convert(int); their
replacements do not exist in Qt 5.15. These helpers pick the right call for
the Qt version being built against.
*/

#ifndef QTCOMPAT_H
#define QTCOMPAT_H

#include <QMetaType>
#include <QMouseEvent>
#include <QPointF>
#include <QVariant>

namespace elabtsaot {

//! Position of a mouse event in the receiving widget's coordinates
inline QPointF eventPosition(QMouseEvent const* event){
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return event->position();
#else
  return event->localPos();
#endif
}

//! Converts v in place to the given type; returns true on success
inline bool convertVariant(QVariant& v, QMetaType::Type type){
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
  return v.convert(QMetaType(type));
#else
  return v.convert(static_cast<int>(type));
#endif
}

} // end of namespace elabtsaot

#endif // QTCOMPAT_H
