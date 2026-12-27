
#include "powersystemeditor.h"
using namespace elabtsaot;

#include "powersystem.h"
#include "powersystemeditordialogs.h"
#include "tabularpowersystemeditor.h"
#include "schematiceditor.h"
#include "pwsschematicmodel.h"
#include "pwsmodelelement.h"

#include <QToolBar>
#include <QAction>
#include <QComboBox>
#include <QIcon>
#include <QPoint>
#include <QSplitter>
#include <QVector>
#include <QWidget>

#include <iostream>
using std::cout;
using std::endl;

using std::pair;

PowersystemEditor::PowersystemEditor( Powersystem* pws,
                                      PwsModel* const pwsModel0,
                                      QWidget* parent ) :
    QSplitter(Qt::Vertical, parent),
    _pws(pws),
    _smd(new PwsSchematicModel(pws)),
    _pwsModel0(pwsModel0),
    _tbl(new TabularPowersystemEditor( _pws, true, this )),
    _sch(new SchematicEditor(_pws, _smd, this)){

  // ----- Tabular editor -----
  addWidget(_tbl);

  // ----- Network editor (tabular & schematic) toolbar -----
  auto* ntwToolbar = new QToolBar("Network editor toolbar", this);
  addWidget( ntwToolbar );
  ntwToolbar->setFixedHeight(30);

  // -- Separator
  // Reset schematic act (button)
  auto* resetSchematicAct = new QAction( QIcon(":/images/reset.png"),
                                            "Reset schematic", ntwToolbar );
  ntwToolbar->addAction( resetSchematicAct );
  connect(resetSchematicAct, &QAction::triggered,
          this, &PowersystemEditor::resetSchematicSlot);

  // -- Separator
  ntwToolbar->addSeparator();

  // Clear power system act (button)
  auto* clearPowersystemAct = new QAction( QIcon(":/images/clearall.png"),
                                              "Clear power system", ntwToolbar);
  ntwToolbar->addAction( clearPowersystemAct );
  connect(clearPowersystemAct, &QAction::triggered,
          this, &PowersystemEditor::clearPowersystem);

  // Remove selected elements act (button)
  auto* removeElementAct = new QAction( QIcon(":/images/delete.png"),
                                        "Remove selected elements", ntwToolbar );
  ntwToolbar->addAction( removeElementAct );
  connect(removeElementAct, &QAction::triggered,
          this, &PowersystemEditor::removeSelectedElements);

  // Edit selected element act (button)
  auto* editElementAct = new QAction( QIcon(":/images/edit.png"),
                                         "Edit element", ntwToolbar );
  ntwToolbar->addAction( editElementAct );
  connect(editElementAct, &QAction::triggered,
          this, &PowersystemEditor::editElement);

  // Add bus act (button)
  auto* addBusAct = new QAction ( QIcon(":/images/bus.png"),
                                     "Add bus", ntwToolbar);
  ntwToolbar->addAction( addBusAct );
  connect(addBusAct, &QAction::triggered,
          this, &PowersystemEditor::addBusSlot);

  // Add branch act (button)
  auto* addBranchAct = new QAction ( QIcon(":/images/branch.png"),
                                        "Add branch", ntwToolbar);
  ntwToolbar->addAction( addBranchAct );
  connect(addBranchAct, &QAction::triggered,
          this, &PowersystemEditor::addBranchSlot);

  // Add generator act (button)
  auto* addGeneratorAct = new QAction ( QIcon(":/images/generator.png"),
                                           "Add generator", ntwToolbar);
  ntwToolbar->addAction( addGeneratorAct );
  connect(addGeneratorAct, &QAction::triggered,
          this, &PowersystemEditor::addGeneratorSlot);

  // Add load act (button)
  auto* addLoadAct = new QAction ( QIcon(":/images/load.png"),
                                      "Add load", ntwToolbar);
  ntwToolbar->addAction( addLoadAct );
  connect(addLoadAct, &QAction::triggered,
          this, &PowersystemEditor::addLoadSlot);

  // Validate powersystem button (action)
  auto* validateAct = new QAction( QIcon(":/images/validate.png"),
                                      "Validate powersystem", ntwToolbar );
  ntwToolbar->addAction( validateAct );
  connect(validateAct, &QAction::triggered,
          this, &PowersystemEditor::validatePowersystem);

  // -- Separator
  ntwToolbar->addSeparator();

  // Zoom in button (action)
  auto* zoomInAct = new QAction( QIcon(":/images/zoom-in.png"),
                                    "Zoom in", ntwToolbar );
  ntwToolbar->addAction( zoomInAct );
  connect(zoomInAct, &QAction::triggered,
          _sch, &SchematicEditor::zoomIn);

  // Zoom out button (action)
  auto* zoomOutAct = new QAction( QIcon(":/images/zoom-out.png"),
                                     "Zoom out", ntwToolbar );
  ntwToolbar->addAction( zoomOutAct );
  connect(zoomOutAct, &QAction::triggered,
          _sch, &SchematicEditor::zoomOut);

  // Zoom fit button (action)
  auto* zoomFitAct = new QAction( QIcon(":/images/zoom-fit.png"),
                                     "Zoom fit", ntwToolbar );
  ntwToolbar->addAction( zoomFitAct );
  connect(zoomFitAct, &QAction::triggered,
          _sch, &SchematicEditor::zoomFit);

  // Take snapshot view (action)
  auto* takeSnapshotAct = new QAction( QIcon(":/images/snapshot.png"),
                                          "Take snapshot", ntwToolbar );
  ntwToolbar->addAction( takeSnapshotAct );
  connect(takeSnapshotAct, &QAction::triggered,
          _sch, &SchematicEditor::snapshot);

  // ----- Schematic editor -----
  addWidget(_sch);

  connect(_tbl, &TabularPowersystemEditor::componentSelected,
          _sch, &SchematicEditor::componentSelectedSlot);
}

PowersystemEditor::~PowersystemEditor(){ delete _smd; }

int PowersystemEditor::init(){

  // Update the powersystem schematic model
  int ans = _smd->init();
  if ( ans ) return 1;
  ans = _smd->planarizeSchematic(_pws);
  if ( ans ) return 2;

  // Update other models associated with the powersyste
  if (_pwsModel0)
    _pwsModel0->init();

  // Update the GUI
  updt();

  return 0;
}

int PowersystemEditor::init( PwsSchematicModel* smd ){

  // Validate the new schematic model against the current powersystem
  int ans = smd->validate();
  if ( ans ) return 1;

  // If validation was successful then copy the provided schematic model
  ans = _smd->copy( *smd );
  if ( ans ) return 2;

  // Update the GUI
  updt();

  return 0;
}

void PowersystemEditor::updt(){
  _tbl->updt();
  _sch->repaint();
}

PwsSchematicModel* PowersystemEditor::smd(){ return _smd; }
PwsSchematicModel const* PowersystemEditor::smd() const{ return _smd; }

void PowersystemEditor::resetSchematicSlot(){

  int ans = _smd->planarizeSchematic(_pws);
  if ( ans )
    cout << "Reset schematic failed with code " << ans << endl;
  else
    cout << "Reset schematic succeeded!" << endl;

  // Update the GUI
  updt();

  return;
}

void PowersystemEditor::clearPowersystem(){

  _pws->clear();
  _smd->clear();
  if (_pwsModel0)
    _pwsModel0->clear();

  _tbl->updt();
  _sch->clearSelected();
  _sch->repaint();

  return;
}

void PowersystemEditor::removeSelectedElements(){

  // PERHAPS: if ( _tbl->hasFocus() ){ ... } else if ( _sch->hasFocus() ){ ... }

  // Schematic editor has focus so delete elements selected in the schematic
  // view
  // --- Determine selected elements ---
  QVector< pair<int,int> > selectedElements = _sch->selected();

  // --- Remove selected elements from the powersystem and the component model ---
  int type = 0;
  unsigned int extId = 0;
  for(unsigned int k = 0 ; static_cast<int>(k)!=selectedElements.size() ; ++k){
    type = selectedElements.at(static_cast<int>(k)).first;
    extId = selectedElements.at(static_cast<int>(k)).second;
    switch ( type ){
    case PWSMODELELEMENTTYPE_BUS:
      _pws->deleteBus( extId , true );
      break;
    case PWSMODELELEMENTTYPE_BR:
      _pws->deleteBranch( extId );
      break;
    case PWSMODELELEMENTTYPE_GEN:
      _pws->deleteGen( extId );
      break;
    case PWSMODELELEMENTTYPE_LOAD:
      _pws->deleteLoad( extId );
      break;
    default:
      break;
    }

    // Remove element from the powersystem schematic model
    _smd->remElement( type, extId );
    // Remove element from other models associated with the powersystem
    if (_pwsModel0)
      _pwsModel0->remElement( type, extId );
  }

  // --- Update tabular and schematic views ---
  _tbl->updt();
  _sch->clearSelected();
  _sch->repaint();

  return;
}

void PowersystemEditor::editElement(){
  if ( _tbl->hasFocus() ){
    // Tabular editor has focus so edit elements selected in the tabular view
    // TODO: delete selected elements in tabular view

  } else if ( _sch->hasFocus() ){
    // Schematic editor has focus so edit elements selected in the schematic
    // view

    // --- Determine selected elements ---
    QVector< pair<int,int> > selectedElements = _sch->selected();
    if ( selectedElements.size() > 1 )
      // Cannot edit element if more than one selected!
      return;

    int type = selectedElements.at(0).first;
    unsigned int extId = selectedElements.at(0).second;
    int ans = 0;
    switch ( type ){
    case PWSMODELELEMENTTYPE_BUS:{
      Bus* pBus = nullptr;
      ans = _pws->getBus( extId , pBus );
      if ( ans ){
        cout << "Powersystem::getBus() failed" << endl;
        return;
      }
      ans = pwsEditorDialogs::busDialog( pBus );
      // If dialog failed then exit without doing nothing
      if ( ans )
        return;
      break; }

    case PWSMODELELEMENTTYPE_BR:{
      Branch* pBr= nullptr;
      ans = _pws->getBranch( extId , pBr );
      if ( ans ){
        cout << "Powersystem::getBranch() failed" << endl;
        return;
      }
      ans = pwsEditorDialogs::branchDialog( pBr );
      // If dialog failed then exit without doing nothing
      if ( ans )
        return;
      break; }

    case PWSMODELELEMENTTYPE_GEN:{
      Generator* pGen = nullptr;
      ans = _pws->getGenerator( extId , pGen );
      if ( ans ){
        cout << "Powersystem::getGenerator() failed" << endl;
        return;
      }
      ans = pwsEditorDialogs::genDialog( pGen );
      // If dialog failed then exit without doing nothing
      if ( ans )
        return;
      break; }

    case PWSMODELELEMENTTYPE_LOAD:{
      Load* pLoad = nullptr;
      ans = _pws->getLoad( extId , pLoad );
      if ( ans ){
        cout << "Powersystem::getLoad() failed" << endl;
        return;
      }
      ans = pwsEditorDialogs::loadDialog( pLoad );
      // If dialog failed then exit without doing nothing
      if ( ans )
        return;
      break; }

    default:
      break;
    }
  }

  // --- Update the tabular and the schematic views ---
  _tbl->updt();

  return;
}

void PowersystemEditor::addBusSlot(){

  // --- Pop up bus dialog ---
  Bus bus;
  int ans = pwsEditorDialogs::busDialog( &bus );
  // If dialog failed then exit without doing nothing
  if ( ans )
    return;
  // otherwise ...

  // --- Add bus to the powersystem ---
  _pws->addBus(bus);

  // --- Add the bus element (in the middle of the '_sch' widget) ---
  QPoint temp = QPoint( _sch->width()/2 , _sch->height()/2 );
  if (_sch->isInvertible() ){
    temp = _sch->inverseTransform().map( temp );
  } else{
    // Should never happen!
    return;
  }
  ans = _smd->addBusElement( bus, temp.x(), temp.y() );
  if ( ans ){
    cout << "Adding bus element to the powersystem schematic model "
         << "failed with code " << ans << endl;
    return;
  }

  // --- Add the element to other models associated with the powersystem ---
  if (_pwsModel0)
    _pwsModel0->addBusElement( bus, true );

  // --- Update the tabular and the schematic views ---
  _tbl->updt();
  _sch->repaint();

  return;
}

void PowersystemEditor::addBranchSlot(){

  // --- Pop up branch dialog ---
  Branch branch;
  int ans = pwsEditorDialogs::branchDialog( &branch );
  // If dialog failed then exit without doing nothing
  if ( ans )
    return;
  // otherwise ...

  // --- Add branch to the powersystem ---
  _pws->addBranch( branch );

  // --- Add the branch element to the powersystem schematic model ---
  ans = _smd->addBranchElement( branch );
  if ( ans ){
    cout << "Adding branch element to the powersystem schematic model "
         << "failed with code " << ans << endl;
    return;
  }

  // --- Add the element to other models associated with the powersystem ---
  if (_pwsModel0)
    _pwsModel0->addBranchElement( branch, true );

  // --- Update the tabular and the schematic views ---
  _tbl->updt();
  _sch->repaint();

  return;
}

void PowersystemEditor::addGeneratorSlot(){

  // --- Pop up generator dialog ---
  Generator gen;
  int ans = pwsEditorDialogs::genDialog( &gen );
  // If dialog failed then exit without doing nothing
  if ( ans )
    return;
  // otherwise ...

  // --- Add generator to the powersystem ---
  _pws->addGen( gen );

  // --- Add the generator component to the powersystem schematic model ---
  ans = _smd->addGenElement( gen );
  if ( ans ){
    cout << "Adding generator element to the powersystem schematic model "
         << "failed with code " << ans << endl;
    return;
  }

  // --- Add the element to other models associated with the powersystem ---
  if (_pwsModel0)
    _pwsModel0->addGenElement( gen, true );

  // --- Update the tabular and the schematic views ---
  _tbl->updt();
  _sch->repaint();

  return;
}

void PowersystemEditor::addLoadSlot(){

  // --- Pop up load dialog ---
  Load load;
  int ans = pwsEditorDialogs::loadDialog( &load );
  // If dialog failed then exit without doing nothing
  if ( ans )
    return;
  // otherwise ...

  // --- Add the load to the powersystem ---
  _pws->addLoad( load );

  // --- Add the load component to the powersystem schematic model ---
  ans = _smd->addLoadElement( load );
  if ( ans ){
    cout << "Adding load element to the powersystem schematic model "
         << "failed with code " << ans << endl;
    return;
  }

  // --- Add the element to other models associated with the powersystem ---
  if (_pwsModel0)
    _pwsModel0->addLoadElement( load, true );

  // --- Update tabular and the schematic views ---
  _tbl->updt();
  _sch->repaint();

  return;
}

void PowersystemEditor::validatePowersystem(){
  int ans = _pws->validate();
  if( ans )
    cout << "Network validation failed with code " << ans << "." << endl;
  else
    cout << "Network validation succeeded." << endl;

  return;
}
