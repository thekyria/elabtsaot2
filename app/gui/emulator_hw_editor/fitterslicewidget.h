/*!
\file fitterslicewidget.h
\brief Definition file for class FitterSliceWidget

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Fragkiskos Koufogiannis, fkoufis at gmail dot com
\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef FITTERSLICEWIDGET_H
#define FITTERSLICEWIDGET_H

#include "slicewidget.h"
#include <QPoint>
#include <QWidget>

namespace elabtsaot{

class EmulatorBranch;

class FitterSliceWidget : public SliceWidget {

  Q_OBJECT

 public:

  FitterSliceWidget( Slice const* slc, QWidget* parent = nullptr );
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void toggleReal();
  void toggleReal(bool showReal);

  bool isShowingReal() const;

 signals:

  void fittingPositionClicked( int emulator_tab,
                               int emulator_row,
                               int emulator_col,
                               int emulator_elm );

 private:

  void _drawRealMark(QPainter& painter, QPoint topleft) const;
  void _drawFitterBranch(QPainter& painter, QPointF p, QPointF q,
                         EmulatorBranch const& embr) const;

  static bool _isShowingReal;

};

} // end of namespace elabtsaot

#endif // FITTERSLICEWIDGET_H
