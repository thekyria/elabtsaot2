
#include "schematiceditor.h"

#include "qtcompat.h"
using namespace elabtsaot;

#include "powersystem.h"
#include "pwsschematicmodel.h"
#include "branch.h"
#include "bus.h"
#include "generator.h"
#include "load.h"
#include "pwsmodelelement.h"
#include "pwsschematicmodelelement.h"
#include "schematicviewer.h"

#include <QMouseEvent>
#include <QFrame>
#include <QPoint>
#include <QWheelEvent>
#include <QWidget>

using std::set;
using std::pair;
#include <iostream>
#include <cstddef>
#include <cstdlib>
using std::cout;
using std::endl;

constexpr auto SCALEMIN = 0.25;

constexpr auto SCALEMAX = 4;

constexpr auto SCALESTEP = 0.1;

SchematicEditor::SchematicEditor( Powersystem* pws, PwsSchematicModel* smd,
                                  QWidget* parent) :
    SchematicViewer(pws, smd, parent),
    _pws(pws), _smd(smd) {}

void SchematicEditor::mousePressEvent(QMouseEvent* event){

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

  case SCHEDIT_STATE_IDLE:{
    pair<int,int> const comp = _getPointedComponent( QPointF(_xclick, _yclick) );

    if( _selected.indexOf(comp)>=0 ){ // Point is a selected component
      _state = SCHEDIT_STATE_MOVE;
    }else if( comp.first>=0 ){ // Point is an unselected component
      _selected.clear();
      _selected.push_back( comp );
    }else{ // Point is in free-space
      _selected.clear();
      _state = SCHEDIT_STATE_SELECT;
    } }
    break;

  case SCHEDIT_STATE_PREPAN:
    _state = SCHEDIT_STATE_PAN;
    break;

  case SCHEDIT_STATE_PREZOOM:
    _state = SCHEDIT_STATE_ZOOM;
    break;

  case SCHEDIT_STATE_PREGEN:{
    pair<int,int> const comp = _getPointedComponent( QPointF(_xclick, _yclick) );
    if( comp.first == PWSMODELELEMENTTYPE_BUS ){
      // Retrieve bus object
      Bus const* pBus = nullptr;
      _pws->getBus(comp.second, pBus);

      // Create generator object
      Generator gen;
      gen.extId = rand()%1000;
      gen.busExtId = static_cast<int>(pBus->extId);
      _pws->addGen(gen);
      cout << "Generator created." << endl;
      _smd->addGenElement( gen );
    }
    _state = SCHEDIT_STATE_IDLE; }
    break;

  case SCHEDIT_STATE_PRELOAD:{
    pair<int,int> const comp = _getPointedComponent( QPointF(_xclick, _yclick) );
    if( comp.first == PWSMODELELEMENTTYPE_BUS ){
      // Retrieve bus object
      Bus const* pBus = nullptr;
      _pws->getBus(comp.second, pBus);

      // Create load object
      Load load;
      load.extId = rand()%1000;
      load.busExtId = static_cast<int>(pBus->extId);
      _pws->addLoad(load);
      cout << "Load created." << endl;
      _smd->addLoadElement( load );
    }
    _state = SCHEDIT_STATE_IDLE; }
    break;

  default:
    break;
  } // end of switch(_state)

  repaint();

  return QFrame::mousePressEvent(event); // NOLINT(bugprone-parent-virtual-call): replaces, not extends, SchematicViewer's handler
}

void SchematicEditor::mouseMoveEvent(QMouseEvent* event){

  if ( _isInvertible ){
    QPointF const temp = _inverseTransform.map( eventPosition(event) );
    _xmouse = static_cast<float>(temp.x());
    _ymouse = static_cast<float>(temp.y());
  } else{
    // Should never happen!
    return;
  }

  switch( _state ){

  case SCHEDIT_STATE_PAN:
    _xref += (_xmouse - _xclick);
    _yref += (_ymouse - _yclick);
    break;

  case SCHEDIT_STATE_MOVE: {
    int k = 0;
    PwsSchematicModelElement* cdBus = nullptr;
    PwsSchematicModelElement* cdEl = nullptr;
//    int ans;
    int busIntId = 0, elExtId = 0;
    set<size_t> busElMap;
    set<size_t>::iterator i;

    float const dx = _xmouse - _xclick;
    float const dy = _ymouse - _yclick;
    // Necessary! (in fragkis' notation this would be x/y-anchor)
    _xclick = _xmouse;
    _yclick = _ymouse;

    // Cycle through all selected components
    for( k = 0 ; k != _selected.size(); ++k ){
      // Only buses are directly moveable - if other type of comp, continue
      if ( _selected.at(k).first != PWSMODELELEMENTTYPE_BUS )
        continue;

      // Retrieve component element
      cdBus = _smd->element( PWSMODELELEMENTTYPE_BUS, _selected.at(k).second );
      if ( cdBus == nullptr ){
        cout << "Bus update failed! extId = " << _selected.at(k).second << endl;
        continue;
      }
      // Displace bus
      cdBus->x1 += dx; cdBus->y1 += dy;
      cdBus->x2 += dx; cdBus->y2 += dy;

      // Find internal index of bus in the powersystem
      busIntId = _pws->getBus_intId( _selected.at(k).second );

      // --- Move all branches attached to the bus ---
      busElMap = _pws->getBusBrMap(busIntId);
      for ( i = busElMap.begin() ; i != busElMap.end() ; ++i ){
        Branch const* pBr = nullptr;
        elExtId = static_cast<int>(_pws->getBr_extId( *i ));
        if ( _pws->getBranch( elExtId, pBr ) ){
          cout << "Powersystem::getBranch() failed" << endl;
          continue;
        }

        cdEl = _smd->element( PWSMODELELEMENTTYPE_BR, elExtId );
        if ( cdEl == nullptr ){
          cout << "Branch update failed! extId=" << elExtId << endl;
          continue;
        }
        // Displace branch
        if ( pBr->fromBusExtId == static_cast<int>(cdBus->extId) ){
          // Bus moved is at the from end of the branch
          cdEl->x1 += dx;
          cdEl->y1 += dy;
        }
        if ( pBr->toBusExtId == static_cast<int>(cdBus->extId) ){
          // Bus moved is at the to end of the branch
          cdEl->x2 += dx;
          cdEl->y2 += dy;
        }
      }

      // --- Move all generators attached to the bus ---
      busElMap = _pws->getBusGenMap(busIntId);
      for ( i = busElMap.begin() ; i != busElMap.end() ; ++i ){
        elExtId = static_cast<int>(_pws->getGen_extId( *i ));
        cdEl = _smd->element( PWSMODELELEMENTTYPE_GEN, elExtId );
        if ( cdEl == nullptr ){
          cout << "Gen update failed! extId="<< elExtId << endl;
          continue;
        }
        // Displace generator
        cdEl->x1 += dx;
        cdEl->y1 += dy;
        cdEl->x2 += dx;
        cdEl->y2 += dy;
      }

      // --- Move all loads attached to the bus ---
      busElMap = _pws->getBusLoadMap(busIntId);
      for ( i = busElMap.begin() ; i != busElMap.end() ; ++i ){
        elExtId = static_cast<int>(_pws->getLoad_extId( *i ));
        cdEl = _smd->element( PWSMODELELEMENTTYPE_LOAD, elExtId );
        if ( cdEl == nullptr ){
          cout << "Load update failed! extId="<< elExtId << endl;
          continue;
        }
        // Displace Load
        cdEl->x1 += dx;
        cdEl->y1 += dy;
        cdEl->x2 += dx;
        cdEl->y2 += dy;
      }
    }
    break;
  }

  default:
    break;
  } // end of switch(case)

  repaint();

  return QFrame::mouseMoveEvent(event); // NOLINT(bugprone-parent-virtual-call): replaces, not extends, SchematicViewer's handler
}

void SchematicEditor::mouseReleaseEvent(QMouseEvent* event){

  if ( _isInvertible ){
    QPointF const temp = _inverseTransform.map( eventPosition(event) );
    _xmouse = static_cast<float>(temp.x());
    _ymouse = static_cast<float>(temp.y());
  } else{
    // Should never happen!
    return;
  }

  switch( _state ){

  case SCHEDIT_STATE_PAN:
    _state = SCHEDIT_STATE_PREPAN;
    break;

  case SCHEDIT_STATE_ZOOM:
    _state = SCHEDIT_STATE_PREZOOM;
    break;

  case SCHEDIT_STATE_SELECT:
    _selected = _getPointedComponents(QPointF(_xclick,_yclick),
                                     QPointF(_xmouse,_ymouse));
    _state = SCHEDIT_STATE_IDLE;
    break;

  case SCHEDIT_STATE_MOVE:
    _state = SCHEDIT_STATE_IDLE;
    break;

  default:
    break;
  } // end of switch( _state )

  repaint();

  return QFrame::mouseReleaseEvent(event); // NOLINT(bugprone-parent-virtual-call): replaces, not extends, SchematicViewer's handler
}

void SchematicEditor::wheelEvent(QWheelEvent* event){

  // angleDelta() is in [eighths of a degree]; the larger component gives
  // the scroll direction
  QPoint const angle = event->angleDelta();
  bool const horizontal = qAbs(angle.x()) > qAbs(angle.y());
  int const numDegrees = (horizontal ? angle.x() : angle.y()) / 8;
  // normal mice have wheel steps of [15 degrees]
  int const numSteps = numDegrees / 15;

  switch( _state ){

  case SCHEDIT_STATE_PREPAN:
    // do nothing!
    break;

  case SCHEDIT_STATE_IDLE:
  case SCHEDIT_STATE_SELECT:
  case SCHEDIT_STATE_MOVE:
  case SCHEDIT_STATE_PREGEN:
  case SCHEDIT_STATE_PRELOAD:
  case SCHEDIT_STATE_PREBUS:
  case SCHEDIT_STATE_PREBRFR:
  case SCHEDIT_STATE_PREBRTO:
    // Pan view
    if (horizontal){
      // Scroll horizontally
      _xref += static_cast<float>(numSteps * 5);
    } else{ // vertical
      // Scroll vertically
      _yref += static_cast<float>(numSteps * 5);
    }
    break;

  case SCHEDIT_STATE_PREZOOM:
  case SCHEDIT_STATE_ZOOM:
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

  return QFrame::wheelEvent(event); // NOLINT(bugprone-parent-virtual-call): replaces, not extends, SchematicViewer's handler
}
