
#include "gtdaviewer.h"
using namespace elabtsaot;

#include "powersystem.h"
#include "pwsschematicmodel.h"
#include "pwsmodelelement.h"
#include "pwsschematicmodelelement.h"
#include "schematicviewer.h"

#include <QPaintEvent>
#include <QPainter>
#include <QBrush>
#include <QColor>
#include <QObject>
#include <QPen>
#include <QPoint>
#include <QWidget>
#include <utility>
#include <map>

using std::map;
using std::pair;

GTDAViewer::GTDAViewer( Powersystem const* pws, PwsSchematicModel const* smd,
                        QWidget* parent ) :
    SchematicViewer(pws, smd, parent),
    _smd(smd) {}

int GTDAViewer::init(){
  // Clear internal graphical
  _brGenStab.clear();
  _cctMap.clear();
  enterIdleMode();
  return 0;
}

void GTDAViewer::paintEvent(QPaintEvent* event){

  // --- Set up painter ---
  QPainter painter(this);
  // Setup painter transforms
  _translationTransform.reset();
  _translationTransform.translate( _xref , _yref);
  _scalingTransform.reset();
  _scalingTransform.scale( _scale , _scale );
  // Final transformation: [translation] followed by a [scaling]
  _finalTransform = _scalingTransform * _translationTransform;
  painter.setTransform(_finalTransform);
  // Calculate inverse transform for mouse tracking reasons
  _inverseTransform = _finalTransform.inverted( &_isInvertible );

  // --- Draw widget ---
  _drawGrid( painter );
  _drawComponents( painter );
  _drawSelectionMarkers( painter );

  switch ( _mode ){
  case GTDAVIEWER_MODE_IDLE:
    break;
  case GTDAVIEWER_MODE_BRSTABCHECK:
    _drawBrStabCheck( painter );
    _drawBrStabCheckSelectionMarkers( painter );
    break;
  case GTDAVIEWER_MODE_CCTCHECK:
    _drawCCTCheck( painter );
    break;
  default:
    // Do nothing
    break;
  }

  event->accept();
}

void GTDAViewer::enterIdleMode() {
  _mode = GTDAVIEWER_MODE_IDLE;
  repaint(); // update widget
  return;
}

void GTDAViewer::enterBrStabCheckMode(
  map<unsigned int,map<unsigned int,bool> > brGenStab){

  _mode = GTDAVIEWER_MODE_BRSTABCHECK;
  _brGenStab = std::move(brGenStab);

//  // DEBUG ------------
//  cout << "GTDAViewer::enterBrStabCheckMode()" << endl;
//  for ( map<unsigned int,map<unsigned int,bool> >::const_iterator brEntry = _brGenStab.begin() ;
//        brEntry != _brGenStab.end() ; ++brEntry ){
//    cout << "Generator stability for branch " << brEntry->first << ": " << endl;
//    for ( map<unsigned int,bool>::const_iterator genEntry = (brEntry->second).begin() ;
//          genEntry != (brEntry->second).end() ; ++genEntry )
//      cout << "gen" << genEntry->first << ": " << genEntry->second << "; ";
//    cout << endl;
//  }
//  // END OF DEBUG -----

  repaint(); // update widget
  return;
}

void GTDAViewer::enterCCTCheckMode(
  std::map<unsigned int, std::pair<double,double> > cctMap ){
  _mode = GTDAVIEWER_MODE_CCTCHECK;
  _cctMap = std::move(cctMap);

  repaint(); // update widget
  return;
}

void GTDAViewer::_drawBrStabCheck( QPainter& painter ) const{

  for (auto const& brEntry : _brGenStab){

    // Determine overall pws stability for fault on branch extId #(brEntry->first)
    bool pwsStable = true;
    for (auto const& genEntry : brEntry.second){
      if (!genEntry.second){
        pwsStable = false;
        break;
      }
    }

    // Draw branch stability marker
    PwsSchematicModelElement const*
        cd = _smd->element(PWSMODELELEMENTTYPE_BR, brEntry.first);
    _drawBrStabMarker(painter, *cd, pwsStable );
  }

  return;
}

void GTDAViewer::_drawBrStabCheckSelectionMarkers( QPainter& painter ){


  // brStabCheck Selection markers are drawn only if:
  // - exactly one component is selected
  // - the selected component is a branch
  if ( _selected.size() != 1)
    return;
  if ( _selected[0].first != PWSMODELELEMENTTYPE_BR )
    return;

  painter.save(); // save painter options

  map<unsigned int, bool> const genStable = _brGenStab[_selected[0].second];
  for (auto const& genEntry : genStable){
    PwsSchematicModelElement const*
        cd = _smd->element( PWSMODELELEMENTTYPE_GEN, genEntry.first );
    _drawGenStabMarker(painter, *cd, genEntry.second);
  }

  painter.restore(); // restore old painter options

  return;
}

void GTDAViewer::_drawBrStabMarker( QPainter& painter,
                                    PwsSchematicModelElement const& brCd,
                                    bool isStable ) const{

  // Assert that argument passed is indeed a branch
  if (brCd.type != PWSMODELELEMENTTYPE_BR ) return;

  // Change painter options according to isStable flag
  painter.save();
  QPen* pen = new QPen( isStable ? QColor(0,255,0, 128) : QColor(255,0,0, 128) );
  pen->setWidth( 5 );
//  pen->setStyle( Qt::DashLine );
  painter.setPen( *pen );

  // Draw component
  QPoint const P0( static_cast<int>(brCd.x1), static_cast<int>(brCd.y1) );
  QPoint const P1( static_cast<int>(brCd.x2), static_cast<int>(brCd.y2) );
  painter.drawLine( P0, P1 );

  // Restore painter options
  painter.restore();

  return;
}

void GTDAViewer::_drawGenStabMarker( QPainter& painter,
                                     PwsSchematicModelElement const& genCd,
                                     bool isStable ) const{
  // Assert that argument passed is indeed a branch
  if ( genCd.type != PWSMODELELEMENTTYPE_GEN ) return;

  // Find bounding box and augment by 2
  float const top = qMin( genCd.y1, genCd.y2 );
  float const bot = qMax( genCd.y1, genCd.y2 );
  float const lef = qMin( genCd.x1, genCd.x2 );
  float const rig = qMax( genCd.x1, genCd.x2 );
  QRect const rect = QRect( QPoint(static_cast<int>(lef-2),static_cast<int>(top-2)), QPoint(static_cast<int>(rig+2),static_cast<int>(bot+2)) );

  // Draw selection rectangle
  painter.save();
  QBrush const brush( isStable ? QColor(0,255,0, 128) :  QColor(255,0,0, 128) );
//  painter.setBrush( brush );
  painter.fillRect( rect, brush );
  painter.restore();

  return;
}

void GTDAViewer::_drawCCTCheck( QPainter& painter ) const{

  for (auto const& brEntry : _cctMap){

    // Retrieve CCT min & max for each branch
    double const cctMin = brEntry.second.first;
    double const cctMax = brEntry.second.second;

    // Draw CCT branch marker
    PwsSchematicModelElement const*
        cd = _smd->element(PWSMODELELEMENTTYPE_BR, brEntry.first);
    _drawCCTBrMarker( painter, *cd, cctMin, cctMax);
  }

  return;
}

void GTDAViewer::_drawCCTBrMarker( QPainter& painter,
                                   PwsSchematicModelElement const& brCd,
                                   double cctMin, double cctMax ) const{

  // Assert that argument passed is indeed a branch
  if (brCd.type != PWSMODELELEMENTTYPE_BR ) return;

  // Save painter options
  painter.save();

  // Draw CCT min marker
  QPoint const P0( static_cast<int>(brCd.x1), static_cast<int>(brCd.y1) );
  QPoint const P1( static_cast<int>(brCd.x2), static_cast<int>(brCd.y2) );
  QPointF const Pmin( (P0+P1)/2 + QPointF(15,0) );
  QString const CCTMinLabel = QString::asprintf("%3.0f ms",cctMin*1000.0);
//  QString CCTMinLabel = QString("%0 ms").arg(cctMin*1000.0);
  QPen const* penMin = new QPen( QColor(0,255,0, 128) );
  painter.setPen( *penMin );
  painter.drawText( Pmin, CCTMinLabel);

  // Draw CCT max marker
  QPointF const Pmax( Pmin + QPointF(0,15) );
  QString const CCTMaxLabel = QString::asprintf("%3.0f ms",cctMax*1000.0);
//  QString CCTMaxLabel = QString("%0 ms").arg(cctMax*1000.0);
  QPen const* penMax = new QPen( QColor(255,0,0, 128) );
  painter.setPen( *penMax );
  painter.drawText( Pmax, CCTMaxLabel );

  // Restore painter options
  painter.restore();

  return;
}
