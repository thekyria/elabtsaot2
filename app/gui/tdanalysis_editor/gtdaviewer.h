/*!
\file gtdaviewer.h

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Theodoros Kyriakidis, thekyria at gmail dot com, Electronics Laboratory
EPFL
*/

#ifndef GTDAVIEWER_H
#define GTDAVIEWER_H

#include "schematicviewer.h"

#include <map>
#include <QWidget>
#include <utility>

namespace elabtsaot{

enum GTDAViewerMode{
  GTDAVIEWER_MODE_IDLE,
  GTDAVIEWER_MODE_BRSTABCHECK,
  GTDAVIEWER_MODE_CCTCHECK
};

class GTDAViewer : public SchematicViewer {

 public:

  GTDAViewer( Powersystem const* pws, PwsSchematicModel const* smd,
              QWidget* parent = nullptr );
  int init();

  void paintEvent(QPaintEvent* event) override;

  void enterIdleMode();
  void enterBrStabCheckMode(
    std::map<unsigned int,std::map<unsigned int,bool> > brGenStab);
  void enterCCTCheckMode(
    std::map<unsigned int, std::pair<double,double> > cctMap );

 private:

  void _drawBrStabCheck( QPainter& painter ) const;
  void _drawBrStabCheckSelectionMarkers( QPainter& painter );
  void _drawBrStabMarker( QPainter& painter,
                          PwsSchematicModelElement const& brCd,
                          bool isStable ) const;
  void _drawGenStabMarker( QPainter& painter,
                           PwsSchematicModelElement const& genCd,
                           bool isStable ) const;
  void _drawCCTCheck( QPainter& painter ) const;
  void _drawCCTBrMarker( QPainter& painter,
                         PwsSchematicModelElement const& brCd,
                         double cctMin, double cctMax ) const;

  PwsSchematicModel const* _smd;
  int _mode{GTDAVIEWER_MODE_IDLE};

  std::map<unsigned int,std::map<unsigned int,bool> > _brGenStab;
  std::map<unsigned int, std::pair<double,double> > _cctMap;

};

} // end of namespace elabtsaot

#endif // GTDAVIEWER_H
