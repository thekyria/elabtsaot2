
#include "schematicviewer.h"

#include "qtcompat.h"
using namespace elabtsaot;

#include "powersystem.h"
#include "pwsschematicmodel.h"
#include "guiauxiliary.h"
#include "branch.h"
#include "bus.h"
#include "generator.h"
#include "load.h"
#include "pwsmodelelement.h"

#include <QColor>
#include <QBrush>
#include <QPen>
#include <QPixmap>
#include <QPainter>
#include <QToolBar>
#include <QFileDialog>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPalette>
#include <QFont>
#include <QFrame>
#include <QImage>
#include <QLine>
#include <QObject>
#include <QPaintEvent>
#include <QPoint>
#include <QTransform>
#include <QVector>
#include <QWheelEvent>
#include <QWidget>

#include <cmath>
using std::pair;
#include <algorithm>
#include <cmath>
using std::min;
using std::max;
#include <iostream>
#include <cstddef>
using std::cout;
using std::endl;

constexpr auto GRID = 10;

constexpr auto SCALEMIN = 0.25;

constexpr auto SCALEMAX = 4;

constexpr auto SCALESTEP = 0.1;

SchematicViewer::SchematicViewer( Powersystem const* pws,
                                  PwsSchematicModel const* smd,
                                  QWidget* parent ) :
    QFrame(parent),
    _pws(pws), _smd(smd){
  setFocusPolicy(Qt::ClickFocus);
  setMinimumHeight(200);
  setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
  setLineWidth( 1 );
  setMidLineWidth( 2 );
  QPalette palette = this->palette();
  palette.setColor( backgroundRole(), QColor(255, 255, 255) );
  setPalette( palette );
  setAutoFillBackground( true );
}

void SchematicViewer::paintEvent(QPaintEvent* event){

  // --- Set up painter ---
  QPainter painter(this);
  // Setup painter transforms
  _translationTransform.reset();
  _translationTransform.translate( _xref , _yref);
  _scalingTransform.reset();
  _scalingTransform.scale( _scale , _scale );
  // Final transformation: [translation] followed by a [scaling]; QTransform
  // a * b applies a first
  _finalTransform = _translationTransform * _scalingTransform;
  painter.setTransform(_finalTransform);
  // Calculate inverse transform for mouse tracking reasons
  _inverseTransform = _finalTransform.inverted( &_isInvertible );

  // --- Draw widget ---
  _drawGrid( painter );
  _drawComponents( painter );
  _drawSelectionMarkers( painter );

  event->accept();
}

void SchematicViewer::mousePressEvent(QMouseEvent* event){

  QPointF temp;
  if ( _isInvertible ){
    temp = _inverseTransform.map( eventPosition(event) );
    _xclick = static_cast<float>(temp.x());
    _yclick = static_cast<float>(temp.y());
    _xmouse = static_cast<float>(temp.x());
    _ymouse = static_cast<float>(temp.y());
  } else{
    // Should never happen!
    return;
  }

  switch( _state ){

  case SCHVIEW_STATE_IDLE:{
    pair<int,int> const comp = _getPointedComponent( QPointF(_xclick, _yclick) );

//    if( _selected.indexOf(comp)>=0 ){ // Point is a selected component
//      _state = SCHVIEW_STATE_MOVE;
//    } else
    if( comp.first>=0 ){ // Point is an unselected component
      _selected.clear();
      _selected.push_back( comp );
    }else{ // Point is in free-space
      _selected.clear();
      _state = SCHVIEW_STATE_SELECT;
    } }
    break;

  case SCHVIEW_STATE_PREPAN:
    _state = SCHVIEW_STATE_PAN;
    break;

  case SCHVIEW_STATE_PREZOOM:
    _state = SCHVIEW_STATE_ZOOM;
    break;

  default:
    break;
  } // end of switch(_state)

  repaint();

  return QFrame::mousePressEvent(event);
}

void SchematicViewer::mouseMoveEvent(QMouseEvent* event){

  if ( _isInvertible ){
    QPointF const temp = _inverseTransform.map( eventPosition(event) );
    _xmouse = static_cast<float>(temp.x());
    _ymouse = static_cast<float>(temp.y());
  } else{
    // Should never happen!
    return;
  }

  switch( _state ){

  case SCHVIEW_STATE_PAN:
    _xref += (_xmouse - _xclick);
    _yref += (_ymouse - _yclick);
    break;

  default:
    break;
  } // end of switch(case)

  repaint();

  return QFrame::mouseMoveEvent(event);
}

void SchematicViewer::mouseReleaseEvent(QMouseEvent* event){

  if ( _isInvertible ){
    QPointF const temp = _inverseTransform.map( eventPosition(event) );
    _xmouse = static_cast<float>(temp.x());
    _ymouse = static_cast<float>(temp.y());
  } else{
    // Should never happen!
    return;
  }

  switch( _state ){

  case SCHVIEW_STATE_PAN:
    _state = SCHVIEW_STATE_PREPAN;
    break;

  case SCHVIEW_STATE_ZOOM:
    _state = SCHVIEW_STATE_PREZOOM;
    break;

  case SCHVIEW_STATE_SELECT:
    _selected = _getPointedComponents(QPointF(_xclick,_yclick),
                                     QPointF(_xmouse,_ymouse));
    _state = SCHVIEW_STATE_IDLE;
    break;

  default:
    break;
  } // end of switch( _state )

  repaint();

  return QFrame::mouseReleaseEvent(event);
}

void SchematicViewer::wheelEvent(QWheelEvent* event){

  // angleDelta() is in [eighths of a degree]; the larger component gives
  // the scroll direction
  QPoint const angle = event->angleDelta();
  bool const horizontal = qAbs(angle.x()) > qAbs(angle.y());
  int const numDegrees = (horizontal ? angle.x() : angle.y()) / 8;
  // normal mice have wheel steps of [15 degrees]
  int const numSteps = numDegrees / 15;

  switch( _state ){

  case SCHVIEW_STATE_PREPAN:
    // do nothing!
    break;

  case SCHVIEW_STATE_IDLE:
  case SCHVIEW_STATE_SELECT:
    // Pan view
    if (horizontal){
      // Scroll horizontally
      _xref += static_cast<float>(numSteps * 5);
    } else{ // vertical
      // Scroll vertically
      _yref += static_cast<float>(numSteps * 5);
    }
    break;

  case SCHVIEW_STATE_PREZOOM:
  case SCHVIEW_STATE_ZOOM:
    // Zoom view
    _scale = static_cast<float>(_scale + numSteps * SCALESTEP);
    if ( _scale < SCALEMIN ){
      // Check zoom out limits
      _scale = SCALEMIN;
    } else if ( _scale > SCALEMAX ){
      // Zoom in
      _scale = SCALEMAX;
    }
    break;

  default:
    break;
  } // end of switch(_state)

  event->accept();
  repaint();

  return QFrame::wheelEvent(event);
}

void SchematicViewer::keyPressEvent(QKeyEvent* event){

  switch( _state ){

  case SCHVIEW_STATE_IDLE:
    if( event->key()==Qt::Key_Alt )
      _state = SCHVIEW_STATE_PREPAN;
    else if( event->key()==Qt::Key_Control )
      _state = SCHVIEW_STATE_PREZOOM;
    break;

  default:
    break;
  } // end of switch( _state )

  return QFrame::keyPressEvent(event);
}
void SchematicViewer::keyReleaseEvent(QKeyEvent* event){

  switch( _state ){

  case SCHVIEW_STATE_PREPAN:
  case SCHVIEW_STATE_PAN:
    if( event->key()==Qt::Key_Alt )
      _state = SCHVIEW_STATE_IDLE;
    break;

  case SCHVIEW_STATE_PREZOOM:
  case SCHVIEW_STATE_ZOOM:
    if( event->key()==Qt::Key_Control )
      _state = SCHVIEW_STATE_IDLE;
    break;
  default:
    break;
  } // end of switch( _state )

  return QFrame::keyReleaseEvent(event);
}

// Getters
void SchematicViewer::clearSelected(){ _selected.clear(); }
QVector< pair<int,int> > SchematicViewer::selected() const{ return _selected; }
bool SchematicViewer::isInvertible() const{ return _isInvertible; }
QTransform SchematicViewer::inverseTransform() const{ return _inverseTransform;}

void SchematicViewer::componentSelectedSlot(int type, unsigned int extId){
  _selected.clear();
  _selected.push_back( pair<int,int>( type , static_cast<int>(extId) ) );

  repaint();

  return;
}

void SchematicViewer::zoomIn(){
  // Maximum zoom in reached
  if( _scale >= SCALEMAX )
    return;

  // Zoom in while respecting the max zoom in limit
  if( _scale+SCALESTEP > SCALEMAX )
    _scale = SCALEMAX;
  else
    _scale += SCALESTEP;

  repaint();
}

void SchematicViewer::zoomOut(){
  // Maximum zoom out reached
  if( _scale <= SCALEMIN )
    return;

  // Zoom out while respecting the max zoom out limit
  if( _scale-SCALESTEP < SCALEMIN )
    _scale = SCALEMIN;
  else
    _scale -= SCALESTEP;

  repaint();
}

void SchematicViewer::zoomFit(){
  // Zoom fit by computing bounding rectangle
  float minx =  10000;
  float maxx = -10000;
  float miny =  10000;
  float maxy = -10000;

  // --- Find bounding corners of viewing canvas ---
  PwsSchematicModelElement const* cd = nullptr;
  size_t mdlId = 0;

  // Cycle through all Buses
  for( mdlId = 0; mdlId!=_smd->busElements_size(); ++mdlId ){

    // Retrieve component element
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_BUS, mdlId);

    // Check for new possible boundary
    if( cd->x1 < minx )
      minx = cd->x1;
    if( cd->x2 < minx )
      minx = cd->x2;
    if( cd->x1 > maxx )
      maxx = cd->x1;
    if( cd->x2 > maxx )
      maxx = cd->x2;
    if( cd->y1 < miny )
      miny = cd->y1;
    if( cd->y2 < miny )
      miny = cd->y2;
    if( cd->y1 > maxy )
      maxy = cd->y1;
    if( cd->y2 > maxy )
      maxy = cd->y2;
  }

  // Cycle through all Branches
  for( mdlId = 0; mdlId!=_smd->branchElements_size(); ++mdlId ){

    // Retrieve component element
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_BR, mdlId);

    // Check for new possible boundary
    if( cd->x1 < minx )
      minx = cd->x1;
    if( cd->x2 < minx )
      minx = cd->x2;
    if( cd->x1 > maxx )
      maxx = cd->x1;
    if( cd->x2 > maxx )
      maxx = cd->x2;
    if( cd->y1 < miny )
      miny = cd->y1;
    if( cd->y2 < miny )
      miny = cd->y2;
    if( cd->y1 > maxy )
      maxy = cd->y1;
    if( cd->y2 > maxy )
      maxy = cd->y2;
  }

  // Cycle through all Generators
  for( mdlId = 0; mdlId!=_smd->genElements_size(); ++mdlId ){

    // Retrieve component element
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_GEN, mdlId);

    // Check for new possible boundary
    if( cd->x1 < minx )
      minx = cd->x1;
    if( cd->x2 < minx )
      minx = cd->x2;
    if( cd->x1 > maxx )
      maxx = cd->x1;
    if( cd->x2 > maxx )
      maxx = cd->x2;
    if( cd->y1 < miny )
      miny = cd->y1;
    if( cd->y2 < miny )
      miny = cd->y2;
    if( cd->y1 > maxy )
      maxy = cd->y1;
    if( cd->y2 > maxy )
      maxy = cd->y2;
  }

  // Cycle through all Loads
  for( mdlId = 0; mdlId!=_smd->loadElements_size(); ++mdlId ){

    // Retrieve component element
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_LOAD, mdlId);

    // Check for new possible boundary
    if( cd->x1 < minx )
      minx = cd->x1;
    if( cd->x2 < minx )
      minx = cd->x2;
    if( cd->x1 > maxx )
      maxx = cd->x1;
    if( cd->x2 > maxx )
      maxx = cd->x2;
    if( cd->y1 < miny )
      miny = cd->y1;
    if( cd->y2 < miny )
      miny = cd->y2;
    if( cd->y1 > maxy )
      maxy = cd->y1;
    if( cd->y2 > maxy )
      maxy = cd->y2;
  }

  // Nothing to fit
  if( minx > maxx || miny > maxy )
    return;

  // Add some padding around bounding rectangle
  minx -= 30; maxx += 30;
  miny -= 30; maxy += 30;

  // Set _xref, _yref and _scale
  _xref = -minx;
  _yref = -miny;
  _scale = min( static_cast<float>(width())/(maxx-minx) , static_cast<float>(height())/(maxy-miny) );
  // Saturate _scale to its bounds
  if( _scale > SCALEMAX )
    _scale = SCALEMAX;
  if( _scale < SCALEMIN )
    _scale = SCALEMIN;

  // Update view
  repaint();
}

void SchematicViewer::snapshot(){

  // --- Find bounding corners of viewing canvas ---
  zoomFit();

  // --- File to save result ---
  QString const filename = guiauxiliary::askFileName("png", false);
  if ( filename.isNull() )
    return;

  // --- Write snapshot to file ---
  // Set up  painter
  QImage img(width(), height(), QImage::Format_ARGB32);
  img.fill( Qt::transparent );
  QPainter painter(&img);

  _drawGrid( painter );
  _drawComponents( painter );

  // Save file
  img.save(filename);
}

void SchematicViewer::_drawGrid(QPainter& painter) const{

  // TODO: purge from '_scale' and '_xref' ...

  QTransform const oldTransform = painter.transform();
  QTransform newTransform;
  newTransform.reset();
  painter.setTransform( newTransform );

  auto xstart = static_cast<float>(fmod(_xref,GRID)*_scale);
  if( xstart<0 )
    xstart += GRID*_scale;
  auto ystart = static_cast<float>(fmod(_yref,GRID)*_scale);
  if( ystart<0 )
    ystart += GRID*_scale;
  // Integer loop counters: a float one adds up rounding errors
  float const step = GRID*_scale;
  for( int i = 0; xstart + static_cast<float>(i)*step < static_cast<float>(width()); ++i )
    for( int j = 0; ystart + static_cast<float>(j)*step < static_cast<float>(height()); ++j )
      painter.drawPoint(static_cast<int>(xstart + static_cast<float>(i)*step), static_cast<int>(ystart + static_cast<float>(j)*step));

  painter.setTransform( oldTransform );
}

void SchematicViewer::_drawComponents(QPainter& painter) const{

  // Setup painter
  painter.setPen( QPen() );
  painter.setBrush( QBrush() );
  painter.setFont(QFont("Helvetica", 12));

  size_t mdlId = 0;
  PwsSchematicModelElement const* cd = nullptr;
  // --- Buses ---
  for( mdlId = 0; mdlId!=_smd->busElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_BUS, mdlId);
    _drawBus(painter, *cd);
  }

  // --- Branches ---
  for( mdlId = 0; mdlId!=_smd->branchElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_BR, mdlId);
    _drawBranch(painter, *cd);
  }

  // --- Generators ---
  for( mdlId = 0; mdlId!=_smd->genElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_GEN, mdlId);
    _drawGenerator(painter, *cd);
  }

  // --- Loads ---
  for( mdlId = 0; mdlId!=_smd->loadElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_LOAD, mdlId);
    _drawLoad(painter, *cd);
  }

  return;
}

void SchematicViewer::_drawBus( QPainter& painter,
                                PwsSchematicModelElement const& busCd ) const{

  // Assert that argument passed is indeed a bus
  if (busCd.type != PWSMODELELEMENTTYPE_BUS )
    // Otherwise do nothing
    return;

  // Retrieve component itself
  Bus const* pBus = nullptr;
  if( _pws->getBus( busCd.extId, pBus ) )
    // If retrieval fails do nothing
    return;

  // Store old brush of the painter for restoring later
  QBrush const oldBrush = painter.brush();

  // Draw component
  QBrush busBrush = QBrush();
  busBrush.setStyle(Qt::SolidPattern);
  busBrush.setColor(QColor(0,0,0));
  painter.setBrush(busBrush);
  painter.drawRect( static_cast<int>(busCd.x1), static_cast<int>(busCd.y1), static_cast<int>(busCd.x2-busCd.x1), static_cast<int>(busCd.y2-busCd.y1) );
  float const xmax = max(busCd.x1, busCd.x2);
  float const ymid = (busCd.y1 + busCd.y2)/2;
  painter.drawText( QPoint( static_cast<int>(xmax+15), static_cast<int>(ymid) ), pBus->name.c_str() );

  // Restore painter's old brush
  painter.setBrush( oldBrush );

  return;
}

void SchematicViewer::_drawBranch( QPainter& painter,
                                   PwsSchematicModelElement const& brCd ) const{

  // Assert that argument passed is indeed a branch
  if (brCd.type != PWSMODELELEMENTTYPE_BR )
    // Otherwise do nothing
    return;

  // Retrieve component itself
  Branch const* pBr = nullptr;
  if( _pws->getBranch( brCd.extId, pBr ) )
    // If retrieval fails do nothing
    return;

  // Draw component
  QPoint const P0( static_cast<int>(brCd.x1), static_cast<int>(brCd.y1) );
  QPoint const P1( static_cast<int>(brCd.x2), static_cast<int>(brCd.y2) );
  painter.drawLine( P0, P1 );
  painter.drawText( (P0+P1)/2 , QString::number(pBr->extId) );

  return;
}

void SchematicViewer::_drawGenerator( QPainter& painter,
                                      PwsSchematicModelElement const& genCd ) const{

  // Assert that argument passed is indeed a generator
  if (genCd.type != PWSMODELELEMENTTYPE_GEN )
    // Otherwise do nothing
    return;

  // Retrieve component itself
  Generator const* pGen = nullptr;
  if( _pws->getGenerator( genCd.extId, pGen ) )
    // If retrieval fails do nothing
    return;

  // Draw component
  painter.setBrush( QBrush() );
  // Compute points of interest - according to generator drawing orientation
  QPoint P0, P1, P2;

//  if ( (genCd.x2 - genCd.x1 == 20) && (genCd.y2 - genCd.y1 == -25) ){
  if ( (genCd.x2 >= genCd.x1) && (genCd.y2 < genCd.y1) ){
    // Up orientation
    P0 = QPoint( static_cast<int>(genCd.x1 + 10), static_cast<int>(genCd.y1) );
    P1 = P0 + QPoint(   0 , -10);
    P2 = P0 + QPoint(   0 , -17);
//  } else if ( (genCd.x2 - genCd.x1 == 25) && (genCd.y2 - genCd.y1 == 20) ){
  } else if ( (genCd.x2 >= genCd.x1) && (genCd.y2 >= genCd.y1) ){
    // Right orientation
    P0 = QPoint( static_cast<int>(genCd.x1), static_cast<int>(genCd.y1 + 10) );
    P1 = P0 + QPoint(  10 ,   0);
    P2 = P0 + QPoint(  17 ,   0);
//  } else if ( (genCd.x2 - genCd.x1 == -20) && (genCd.y2 - genCd.y1 == 25) ){
  } else if ( (genCd.x2 < genCd.x1) && (genCd.y2 >= genCd.y1) ){
    // Down orientation
    P0 = QPoint( static_cast<int>(genCd.x1 - 10), static_cast<int>(genCd.y1) );
    P1 = P0 + QPoint(   0 ,  10);
    P2 = P0 + QPoint(   0 ,  17);
//  } else if ( (genCd.x2 - genCd.x1 == -25) && (genCd.y2 - genCd.y1 == -20) ){
  } else if ( (genCd.x2 < genCd.x1) && (genCd.y2 < genCd.y1) ){
    // Left orientation
    P0 = QPoint( static_cast<int>(genCd.x1), static_cast<int>(genCd.y1 - 10) );
    P1 = P0 + QPoint( -10 ,   0);
    P2 = P0 + QPoint( -17 ,   0);
  } else {
    // Unrecognized orientation! Normally, should never happen
    cout << "Unrecognized generator orientation!" << endl;
  }
  painter.drawLine(P0,P1);
  painter.drawEllipse( QPointF(P2) , 7.0, 7.0 );
  float const xmax = max(genCd.x1, genCd.x2);
  float const ymid = (genCd.y1 + genCd.y2) / 2;
  painter.drawText( QPoint(static_cast<int>(xmax + 15), static_cast<int>(ymid) ), pGen->name.c_str() );

  return;
}

void SchematicViewer::_drawLoad( QPainter& painter,
                                 PwsSchematicModelElement const& loadCd ) const{

  // Assert that argument passed is indeed a load
  if (loadCd.type != PWSMODELELEMENTTYPE_LOAD )
    // Otherwise do nothing
    return;

  // Retrieve component itself
  Load const* pLoad = nullptr;
  if( _pws->getLoad( loadCd.extId, pLoad ) )
    // If retrieval fails do nothing
    return;

  // Draw component
  painter.setBrush( QBrush() );
  // Compute points of interest - according to load drawing orientation
  QPoint P0, P1, P2, P3;

//  if ( (genCd.x2 - genCd.x1 == 20) && (genCd.y2 - genCd.y1 == -25) ){
  if ( (loadCd.x2 >= loadCd.x1) && (loadCd.y2 < loadCd.y1) ){
    // Up orientation
    P0 = QPoint( static_cast<int>(loadCd.x1 + 10), static_cast<int>(loadCd.y1) );
    P1 = P0 + QPoint(  -8 , -10 );
    P2 = P0 + QPoint(   8 , -10 );
    P3 = P0 + QPoint(   0 , -24 );
//  } else if ( (genCd.x2 - genCd.x1 == 25) && (genCd.y2 - genCd.y1 == 20) ){
  } else if ( (loadCd.x2 >= loadCd.x1) && (loadCd.y2 >= loadCd.y1) ){
    // Right orientation
    P0 = QPoint( static_cast<int>(loadCd.x1) , static_cast<int>(loadCd.y1 - 10) );
    P1 = P0 + QPoint(  10 ,   8 );
    P2 = P0 + QPoint(  10 ,  -8 );
    P3 = P0 + QPoint(  24 ,   0 );
//  } else if ( (genCd.x2 - genCd.x1 == -20) && (genCd.y2 - genCd.y1 == 25) ){
  } else if ( (loadCd.x2 < loadCd.x1) && (loadCd.y2 >= loadCd.y1) ){
    // Down orientation
    P0 = QPoint( static_cast<int>(loadCd.x1 - 10) , static_cast<int>(loadCd.y1) );
    P1 = P0 + QPoint(  -8 ,  10 );
    P2 = P0 + QPoint(   8 ,  10 );
    P3 = P0 + QPoint(   0 ,  24 );
//  } else if ( (genCd.x2 - genCd.x1 == -25) && (genCd.y2 - genCd.y1 == -20) ){
  } else if ( (loadCd.x2 < loadCd.x1) && (loadCd.y2 < loadCd.y1) ){
    // Left orientation
    P0 = QPoint( static_cast<int>(loadCd.x1) , static_cast<int>(loadCd.y1 + 10) );
    P1 = P0 + QPoint( -10 ,   8 );
    P2 = P0 + QPoint( -10 ,  -8 );
    P3 = P0 + QPoint( -24 ,   0 );
  } else {
    // Unrecognized orientation! Normally, should never happen
    cout << "Unrecognized generator orientation!" << endl;
  }

  painter.drawLine(P0, (P1+P2)/2);
  painter.drawLine(P1,P2);
  painter.drawLine(P1,P3);
  painter.drawLine(P2,P3);
  float const xmax = max(loadCd.x1, loadCd.x2);
  float const ymid = (loadCd.y1 + loadCd.y2)/2;
  painter.drawText( QPoint(static_cast<int>(xmax + 15), static_cast<int>(ymid)), QString("LD%1").arg(pLoad->extId) );

  return;
}

void SchematicViewer::_drawSelectionMarkers(QPainter& painter) const{

  // Store old pen - so as to restore later
  QPen const oldPen = painter.pen();

  // Create new pen for the selection markers
  QPen pen( QColor( 0, 0, 255, 128) );
  pen.setStyle( Qt::DashLine );
  painter.setPen( pen );

  if( _state == SCHVIEW_STATE_SELECT ){
    // Draw selection rectangle, if applicable
    painter.drawRect( static_cast<int>(_xclick) , static_cast<int>(_yclick) , static_cast<int>(_xmouse-_xclick) , static_cast<int>(_ymouse-_yclick) );

  } else{
    PwsSchematicModelElement const* cd = nullptr;
    for (auto const& k : _selected){

      // Draw selection around a generator/load/bus
      if( k.first    == PWSMODELELEMENTTYPE_BUS
          || k.first == PWSMODELELEMENTTYPE_GEN
          || k.first == PWSMODELELEMENTTYPE_LOAD ){
        // Retrieve component element
        cd = _smd->element( k.first,
                                       k.second );
        if( cd->type < 0 )
          continue;

        // Find bounding box and augment by 2
        float const top = qMin( cd->y1, cd->y2 );
        float const bot = qMax( cd->y1, cd->y2 );
        float const lef = qMin( cd->x1, cd->x2 );
        float const rig = qMax( cd->x1, cd->x2 );
        QRect const rect = QRect( QPoint(static_cast<int>(lef-2),static_cast<int>(top-2)), QPoint(static_cast<int>(rig+2),static_cast<int>(bot+2)) );

        // Draw selection rectangle
        painter.drawRect( rect );
      }

      // Draw selection around a branch
      if( k.first == PWSMODELELEMENTTYPE_BR ){
        cd = _smd->element( PWSMODELELEMENTTYPE_BR,
                                       k.second );
        if( cd->type != PWSMODELELEMENTTYPE_BR )
          continue;

        auto* line = new QLine(static_cast<int>(cd->x1), static_cast<int>(cd->y1), static_cast<int>(cd->x2), static_cast<int>(cd->y2));
        int const oldWidth = pen.width();
        pen.setWidth( 5 );
        painter.setPen( pen );
        painter.drawLine( *line );
        delete line;
        // restore old pen width
        pen.setWidth( oldWidth );
        painter.setPen( pen );
      }
    }
  }

  // Restore old pen
  painter.setPen( oldPen );

  return;
}

pair<int,int> SchematicViewer::_getPointedComponent(float x_t,
                                                    float y_t) const{
  return _getPointedComponent(QPointF(x_t, y_t));
}

pair<int,int> SchematicViewer::_getPointedComponent(QPointF const& p_t) const{
  pair<int,int> ans = pair<int,int>(-1,0);

  PwsSchematicModelElement const* cd = nullptr;
  size_t mdlId = 0;
  // Iterate through all buses' elements
  for( mdlId = 0; mdlId!=_smd->busElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_BUS, mdlId);

    if (  p_t.x() >= cd->x1 && p_t.x() <= cd->x2    // x inside limits of bus
       && p_t.y() >= cd->y1 && p_t.y() <= cd->y2 ){ // y inside limits of bus
      return ans = pair<int,int>(PWSMODELELEMENTTYPE_BUS, cd->extId);
    }
  }

  // Iterate through all branches's elements
  for( mdlId = 0; mdlId!=_smd->branchElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_BR, mdlId);

    // Distance of a point (x,y) from the line passing through {(x1,y1),(y1,y2)}
    // d = abs( (x2-x1)(y1-y)-(x1-x)(y2-y1) ) / sqrt( (x2-x1)^2 + (y2-y1)^2 )
    auto d = static_cast<float>(abs( (cd->x2-cd->x1)*(cd->y1-p_t.y()) - (cd->x1-p_t.x())*(cd->y2-cd->y1) )
              / sqrt( pow(cd->x2-cd->x1,2) + pow(cd->y2-cd->y1,2) ));
    // Find pmid1 - the 25% point of the line (from p1 to p2)
    auto xmid1 = static_cast<float>(0.75*cd->x1 + 0.25*cd->x2);
    auto ymid1 = static_cast<float>(0.75*cd->y1 + 0.25*cd->y2);
    // Find pmid2 - the 75% point of the line (from p1 to p2)
    auto xmid2 = static_cast<float>(0.25*cd->x1 + 0.75*cd->x2);
    auto ymid2 = static_cast<float>(0.25*cd->y1 + 0.75*cd->y2);
    // Find bounding box of pmid1 and pmid2 and augment it by 5 to each direction
    float xmin = min(xmid1, xmid2); xmin -= 5.0;
    float ymin = min(ymid1, ymid2); ymin -= 5.0;
    float xmax = max(xmid1, xmid2); xmax += 5.0;
    float ymax = max(ymid1, ymid2); ymax += 5.0;
    // Check distance from line and that pointed point :) is within line limits
    if( d <= 5                                          // distance within 'limits'
       && xmin <= p_t.x() && p_t.x() <= xmax    // x inside specified x limits
       && ymin <= p_t.y() && p_t.y() <= ymax ){ // y inside specified y limits
      return ans = pair<int,int>(PWSMODELELEMENTTYPE_BR, cd->extId);
    }
  }

  // Iterate through all generators' elements
  for( mdlId = 0; mdlId!=_smd->genElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_GEN, mdlId);

    // Calculate distance from generator's center
    auto d = static_cast<float>(sqrt( pow(p_t.x()-(cd->x1+cd->x2)/2 ,2)
                    + pow(p_t.y()-(cd->y1+cd->y2)/2,2) ));
    if( d < 6 )
      return ans =  pair<int,int>(PWSMODELELEMENTTYPE_GEN, cd->extId);
  }

  // Iterate through all loads' elements
  for( mdlId = 0; mdlId!=_smd->loadElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_LOAD, mdlId);

    // Calculate distance from loads's center
    auto d = static_cast<float>(sqrt( pow(p_t.x()-(cd->x1+cd->x2)/2 ,2)
                    + pow(p_t.y()-(cd->y1+cd->y2)/2,2) ));
    if( d < 6 )
      return ans =  pair<int,int>(PWSMODELELEMENTTYPE_LOAD, cd->extId);
  }

  return ans;
}

QVector< pair<int,int> >
SchematicViewer::_getPointedComponents( float x1_t, float y1_t,
                                        float x2_t, float y2_t ) const{
  return _getPointedComponents( QPointF(x1_t, y1_t), QPointF(x2_t, y2_t) );
}

QVector<pair<int,int> >
SchematicViewer::_getPointedComponents(QPointF const& p1_t,
                                       QPointF const& p2_t) const{
  QVector< pair<int,int> > ans;

  // Find bounding box of the selection
  float sel_xmin = NAN, sel_ymin = NAN, sel_xmax = NAN, sel_ymax = NAN;
  sel_xmin = static_cast<float>(min(p1_t.x(), p2_t.x()));
  sel_ymin = static_cast<float>(min(p1_t.y(), p2_t.y()));
  sel_xmax = static_cast<float>(max(p1_t.x(), p2_t.x()));
  sel_ymax = static_cast<float>(max(p1_t.y(), p2_t.y()));

  PwsSchematicModelElement const* cd = nullptr;
  size_t mdlId = 0;
  float xmin = NAN, xmax = NAN, ymin = NAN, ymax = NAN;
  // Iterate through all buses' elements
  for( mdlId = 0; mdlId!=_smd->busElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_BUS, mdlId);
    // Find bounding box of the component
    xmin = min(cd->x1, cd->x2);
    ymin = min(cd->y1, cd->y2);
    xmax = max(cd->x1, cd->x2);
    ymax = max(cd->y1, cd->y2);
    // Check if selection box completely surrounds bounding box of the component
    if (    sel_xmin <= xmin && sel_ymin <= ymin
         && xmax <= sel_xmax && ymax <= sel_ymax )
      ans.push_back( pair<int,int>(cd->type, cd->extId) );
  }

  // Iterate through all branches's elements
  for( mdlId = 0; mdlId!=_smd->branchElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_BR, mdlId);
    // Find bounding box of the component
    xmin = min(cd->x1, cd->x2);
    ymin = min(cd->y1, cd->y2);
    xmax = max(cd->x1, cd->x2);
    ymax = max(cd->y1, cd->y2);
    // Check if selection box completely surrounds bounding box of the component
    if (    sel_xmin <= xmin && sel_ymin <= ymin
         && xmax <= sel_xmax && ymax <= sel_ymax )
      ans.push_back( pair<int,int>(cd->type, cd->extId) );
  }

  // Iterate through all generators' elements
  for( mdlId = 0; mdlId!=_smd->genElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_GEN, mdlId);
    if( cd->type<0 )
      break;
    // Find bounding box of the component
    xmin = min(cd->x1, cd->x2);
    ymin = min(cd->y1, cd->y2);
    xmax = max(cd->x1, cd->x2);
    ymax = max(cd->y1, cd->y2);
    // Check if selection box completely surrounds bounding box of the component
    if (    sel_xmin <= xmin && sel_ymin <= ymin
         && xmax <= sel_xmax && ymax <= sel_ymax )
      ans.push_back( pair<int,int>(cd->type, cd->extId) );
  }

  // Iterate through all loads' elements
  for( mdlId = 0; mdlId!=_smd->loadElements_size(); ++mdlId ){
    cd = _smd->elementByIndex(PWSMODELELEMENTTYPE_LOAD, mdlId);
    if( cd->type<0 )
      break;
    // Find bounding box of the component
    xmin = min(cd->x1, cd->x2);
    ymin = min(cd->y1, cd->y2);
    xmax = max(cd->x1, cd->x2);
    ymax = max(cd->y1, cd->y2);
    // Check if selection box completely surrounds bounding box of the component
    if (    sel_xmin <= xmin && sel_ymin <= ymin
         && xmax <= sel_xmax && ymax <= sel_ymax )
      ans.push_back( pair<int,int>(cd->type, cd->extId) );
  }

  return ans;
}
