
#include "powerfloweditor.h"
using namespace elabtsaot;

#include "powersystem.h"
#include "ssengine.h"
#include "ssutils.h"
#include "tabularpowersystemeditor.h"
#include "guiauxiliary.h"
#include "importerexporter.h"

#include <QAction>
#include <QToolBar>
#include <QBoxLayout>
#include <QIcon>
#include <QObject>
#include <QSplitter>
#include <QWidget>

#include <boost/numeric/ublas/io.hpp>

#include <iostream>
#include <boost/numeric/ublas/matrix.hpp>
using std::cout;
using std::endl;

PowerFlowEditor::PowerFlowEditor( Powersystem*& pws,
                                  SSEngine* const& sse,
                                  QWidget* parent ) :
    QSplitter(Qt::Vertical,parent),
    _pws(pws),
    _sse(sse),
    _tbl(new TabularPowersystemEditor( _pws, true, this )) {

  addWidget(_tbl);

  // ----- Power flow editor toolbar -----
  auto* pfToolbar = new QToolBar("Power flow toolbar", this);
  addWidget( pfToolbar );
  pfToolbar->setFixedHeight(30);

  // Update view act
  auto* updtAct = new QAction( QIcon(":/images/update.png"), "Update view", pfToolbar );
  pfToolbar->addAction( updtAct );
  connect(updtAct, &QAction::triggered, this, &PowerFlowEditor::updt);

  pfToolbar->addSeparator(); // -- Separator

  auto* resetStateAct = new QAction(QIcon(),"Reset PWS state", pfToolbar);
  pfToolbar->addAction(resetStateAct);
  connect(resetStateAct, &QAction::triggered, this, &PowerFlowEditor::resetPowersystemState);

  auto* calculateYAct = new QAction( QIcon(), "Calculate Y", pfToolbar );
  pfToolbar->addAction( calculateYAct );
  connect(calculateYAct, &QAction::triggered, this, &PowerFlowEditor::calculateYSlot);

  auto* solvePowerFlowAct = new QAction( QIcon(), "Solve power flow", pfToolbar );
  pfToolbar->addAction( solvePowerFlowAct );
  connect(solvePowerFlowAct, &QAction::triggered, this, &PowerFlowEditor::powerFlowPowersystemSlot);

  auto* logPowerFlowAct = new QAction( QIcon(), "Log power flow results", pfToolbar );
  pfToolbar->addAction( logPowerFlowAct );
  connect(logPowerFlowAct, &QAction::triggered, this, &PowerFlowEditor::logPowerFlowResultsSlot);

}

void PowerFlowEditor::updt(){ _tbl->updt(); }

void PowerFlowEditor::resetPowersystemState(){
  if ( _pws->status() == PWSSTATUS_PF )
    _pws->set_status(PWSSTATUS_VALID);
}

void PowerFlowEditor::calculateYSlot() const{
  ublas::matrix<complex,ublas::column_major> Y;
  ssutils::buildY(*_pws,Y);
  cout << "Y: " << Y << endl;
}

void PowerFlowEditor::powerFlowPowersystemSlot() const{
  int const ans = _sse->solvePowerFlow( *_pws);
  if( !ans ){
    cout << "Power flow succeeded." << endl;
    // Update tabular editor to show results
    _tbl->updt();
  }else{
    cout << "Power flow failed with code " << ans << "." << endl;
  }
}

void PowerFlowEditor::logPowerFlowResultsSlot(){

  // Show log power flow results dialog
  bool toConsole = true;
  QString filename;
  int ans = logPowerFlowDialog(&toConsole, filename);
  if ( ans ) return; // file name dialog cancelled

  if ( toConsole )
    ans = io::logPowerSystem(*_pws,std::cout);
  else
    ans = io::logPowerSystem(*_pws,filename.toStdString());

  if ( ans )
    cout << "Logging of power flow results failed! exit code " << ans << endl;

  return;
}

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

int PowerFlowEditor::logPowerFlowDialog(bool* toConsole, QString& filename){
  auto* dialog = new QDialog();
  dialog->setWindowTitle( "Log power flow results" );

  // Main vertical layout
  auto* layMain = new QVBoxLayout();
  dialog->setLayout( layMain );
  // Info label
  auto* infoLabel = new QLabel( "Log power flow results to: " );
  layMain->addWidget( infoLabel );
  // Horizontal button layout
  auto* layButtons = new QHBoxLayout();
  layMain->addLayout( layButtons );
  // Console button
  auto* consoleButton = new QPushButton("Console");
  layButtons->addWidget( consoleButton );
  dialog->connect(consoleButton, &QPushButton::clicked, dialog, &QDialog::reject);
  // File button
  auto* fileButton = new QPushButton("File");
  layButtons->addWidget( fileButton );
  dialog->connect(fileButton, &QPushButton::clicked, dialog, &QDialog::accept);

  // Execute dialog and check resulting argument
  if ( dialog->exec() ){
    // File button was pressed
    *toConsole = false;

    // Get a filename for writing
    QString const tempFilename = guiauxiliary::askFileName("dat", false);
    if ( tempFilename.isNull() )
      return 1;

    filename = tempFilename;

  } else {
    // Console button was pressed
    *toConsole = true;
    filename.clear();
  }

  return 0;
}
