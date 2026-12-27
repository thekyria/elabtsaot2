
#include "ssanalysiseditor.h"
using namespace elabtsaot;

#include "propertydialog.h"
#include "powerfloweditor.h"
#include "moteurrenard.h"
#include "moteurlapack.h"
#include "moteurfengtian.h"
#include "property.h"
#include "property_t.h"

#include <QToolBar>
#include <QAction>
#include <QComboBox>
#include <QIcon>
#include <QObject>
#include <QSplitter>
#include <QTabWidget>
#include <QVariant>
#include <QWidget>

using std::vector;
using std::list;
#include <iostream>
using std::cout;
using std::endl;

enum AnalysisEditorTDESelection{
  SSANL_SSE_MRN,
  SSANL_SSE_MLP,
//  SSANL_SSE_MAT,
  SSANL_SSE_FEN
};

SSAnalysisEditor::SSAnalysisEditor( Powersystem*& pws,
                                    SSEngine*& sse,
                                    MoteurRenard* sse_mrn,
                                    MoteurLapack* sse_mlp,
                                    MoteurFengtian* sse_fen,
                                    QWidget* parent ) :
    QSplitter(Qt::Vertical, parent),
    _sse(sse),
    _sse_mrn(sse_mrn),
    _sse_mlp(sse_mlp),
    _sse_fen(sse_fen) {

  setMinimumHeight(300);

  // ----- Network editor engine toolbar -----
  auto* sseToolbar = new QToolBar("Steady state engine toolbar", this);
  addWidget( sseToolbar );
  sseToolbar->setFixedHeight(30);

  ssEngineSelectBox = new QComboBox(this);
  sseToolbar->addWidget(ssEngineSelectBox);
  ssEngineSelectBox->addItem( QIcon(),
                            QString::fromStdString(sse_mrn->SSDescription()),
                            QVariant(SSANL_SSE_MRN) );
  ssEngineSelectBox->addItem( QIcon(),
                            QString::fromStdString(sse_mlp->SSDescription()),
                            QVariant(SSANL_SSE_MLP) );
  ssEngineSelectBox->addItem( QIcon(),
                              QString::fromStdString(sse_fen->SSDescription()),
                              QVariant(SSANL_SSE_FEN) );
  connect(ssEngineSelectBox, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &SSAnalysisEditor::SSEngineSelectionSlot);

  // Set options
  auto* setOptionsAct = new QAction( QIcon(), "Set options", sseToolbar );
  sseToolbar->addAction( setOptionsAct );
  connect(setOptionsAct, &QAction::triggered,
          this, &SSAnalysisEditor::SSsetOptionsSlot);

  // ----- Container tab widget -----
  auto* TDAnalysisTabWidget(new QTabWidget(this));
  this->addWidget( TDAnalysisTabWidget );

  // Power flow editor tab
  powerFlowEditor = new PowerFlowEditor( pws, sse, this);
  TDAnalysisTabWidget->addTab( powerFlowEditor, "Power Flow" );
}

void SSAnalysisEditor::updt(){ powerFlowEditor->updt(); }

void SSAnalysisEditor::SSEngineSelectionSlot(int index){
  switch ( ssEngineSelectBox->itemData(index).toInt() ){
  case SSANL_SSE_MLP:
    _sse = _sse_mlp;
    break;
  case SSANL_SSE_FEN:
    _sse = _sse_fen;
    break;
  case SSANL_SSE_MRN:
  default:
    _sse = _sse_mrn;
    break;
  }
  cout << "Steady state engine set to: " << _sse->SSDescription() << endl;
}

void SSAnalysisEditor::SSsetOptionsSlot(){
  list<elabtsaot::property> optionValues = _sse->getPropertyList();
  vector<property_type> const availableOptions = _sse->getPropertyTypes();
  PropertyDialog dialog( availableOptions, optionValues );
  int const ans = dialog.exec();
  if ( ans ) return;
  _sse->updateProperties( optionValues );
}
