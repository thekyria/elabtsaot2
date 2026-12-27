
#include "mappereditor.h"
using namespace elabtsaot;

#include "emulator.h"

#include "tabularmappereditor.h"
#include "mapperemulatoreditor.h"

#include <QToolBar>
#include <QAction>
#include <QIcon>
#include <QSplitter>
#include <QWidget>

#include <iostream>
using std::cout;
using std::endl;
#include <utility>

MapperEditor::MapperEditor( Emulator* emu, QWidget* parent ) :
    QSplitter(Qt::Vertical, parent ), _emu(emu){

  // --- Tabular component editor ---
  tbl = new TabularMapperEditor( emu->mmd(), false, this );
  addWidget( tbl );
  connect(tbl, &TabularMapperEditor::componentSelected,
          this, &MapperEditor::componentSelectedSlot);

  // --- Emulator editor (mapper edition) ---
  mee = new MapperEmulatorEditor( emu->pws(), emu->mmd(), emu->emuhw(), this );
  addWidget( mee );
  connect(mee, &MapperEmulatorEditor::mappingPositionClicked,
          this, &MapperEditor::mappingPositionClickedSlot);

  // --- Mapper editor toolbar ---
  auto* mapToolbar = new QToolBar("Mapper editor toolbar", this);
  this->addWidget( mapToolbar );
  mapToolbar->setFixedHeight(30);

  // Update view act
  auto* updtAct = new QAction( QIcon(":/images/update.png"),
                                  "Update mapper editor view", mapToolbar );
  mapToolbar->addAction( updtAct );
  connect(updtAct, &QAction::triggered,
          this, &MapperEditor::updt);

  mapToolbar->addSeparator(); // -- Separator

  // Reset mapping act (button)
  auto* resetMappingAct = new QAction( QIcon(":/images/reset.png"),
                                          "Reset mapping", mapToolbar );
  mapToolbar->addAction(resetMappingAct);
  connect(resetMappingAct, &QAction::triggered,
          this, &MapperEditor::resetMappingSlot);

  // Automap act (button)
  auto* autoMappingAct = new QAction( QIcon(":/images/execute.png"),
                                         "Automap", mapToolbar );
  mapToolbar->addAction(autoMappingAct);
  connect(autoMappingAct, &QAction::triggered,
          this, &MapperEditor::autoMappingSlot);

  // Validate mapping act (button)
  auto* validateMappingAct = new QAction( QIcon(":/images/validate.png"),
                                             "Validate mapping", mapToolbar );
  mapToolbar->addAction(validateMappingAct);
  connect(validateMappingAct, &QAction::triggered,
          this, &MapperEditor::validateMappingSlot);

  mapToolbar->addSeparator(); // -- Separator

  // Unmap act (button)
  auto* unmapComponentAct = new QAction( QIcon(":/images/unmap.png"),
                                            "Unmap component", mapToolbar);
  mapToolbar->addAction(unmapComponentAct);
  connect(unmapComponentAct, &QAction::triggered,
          this, &MapperEditor::unmapComponentSlot);

  mapToolbar->addSeparator(); // -- Separator

  // Zoom in act (button)
  auto* zoomInAct = new QAction( QIcon(":/images/zoom-in.png"),
                                    "Zoom in", mapToolbar );
  mapToolbar->addAction(zoomInAct);
  connect(zoomInAct, &QAction::triggered, mee, &MapperEmulatorEditor::zoomIn);

  // Zoom out act (button)
  auto* zoomOutAct = new QAction( QIcon(":/images/zoom-out.png"),
                                     "Zoom out", mapToolbar );
  mapToolbar->addAction(zoomOutAct);
  connect(zoomOutAct, &QAction::triggered, mee, &MapperEmulatorEditor::zoomOut);

  // Zoom fit act (button)
  auto* zoomFitAct = new QAction( QIcon(":/images/zoom-fit.png"),
                                     "Zoom fit", mapToolbar );
  mapToolbar->addAction(zoomFitAct);
  connect(zoomFitAct, &QAction::triggered, mee, &MapperEmulatorEditor::zoomFit);

  mapToolbar->addSeparator(); // -- Separator
}

// init() initializes the editors gui (rebuilds it) according to the feeder
// backend structures
int MapperEditor::init(){

  if ( mee->init() )
    return 3;

  updt();

  return 0;
}

// updt() updates the editors gui (only repaints it) according to the feeder
// backend structures
void MapperEditor::updt(){

  _emu->cleaMappingHints();

  _selected.clear();
  tbl->clearSelection();
  tbl->updt();
  mee->repaintTabs();

  return;
}

void MapperEditor::resetMappingSlot(){

  int const ans = _emu->resetMapping();
  if ( ans )
    cout << "Reset mapping failed with exit code " << ans << endl;
  else
    cout << "Reset mapping succeeded!" << endl;

  updt();

  return;
}

void MapperEditor::autoMappingSlot(){

  int const ans = _emu->autoMapping();
  if ( ans )
    cout << "Automatic mapping failed with exit code " << ans << endl;
  else
    cout << "Automatic mapping succeeded!" << endl;

  updt();

  return;
}

void MapperEditor::validateMappingSlot(){

  int const ans = _emu->validateMapping();
  if ( ans )
    cout << "Validation of current mapping failed with exit code "<<ans << endl;
  else
    cout << "Validation of current mapping succeeded!" << endl;

  updt();

  return;
}

void MapperEditor::unmapComponentSlot(){

  for (auto const& k : _selected)
    _emu->unmapComponent( k.first, k.second );

  updt();

  return;
}

void MapperEditor::componentSelectedSlot(int type, unsigned int extId){

  _selected.clear();
  _selected.emplace_back(type,extId);

  _emu->hintComponent( type, extId );

  mee->repaintTabs();

  return;
}

void MapperEditor::mappingPositionClickedSlot( int mapper_tab,
                                               int mapper_row,
                                               int mapper_col ){

  if ( _selected.size() == 1 ){
    int const type = _selected.at(0).first;
    unsigned int const extId = _selected.at(0).second;
    int const ans = _emu->mapComponent( type, extId,
                                  mapper_tab, mapper_row, mapper_col );
    if ( ans ){
      cout << "Mapping of component: " << _selected.at(0).first << ","
                                       << _selected.at(0).second << " ";
      cout << "at position " << mapper_tab << ","
                             << mapper_row << ","
                             << mapper_col << " ";
      cout << "failed with code " << ans << endl;

    } else{
      cout << "Mapping of component: " << _selected.at(0).first << ","
                                       << _selected.at(0).second << " ";
      cout << "at position " << mapper_tab << ","
                             << mapper_row << ","
                             << mapper_col << " ";
      cout << "succeeded!" << endl;

      updt();
    }
  }

  return;
}
