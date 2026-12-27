
#include "resultsrequestdetailsdialog.h"
using namespace elabtsaot;

#include "tdresults.h"

#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QGroupBox>
#include <QTextEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QAbstractItemView>
#include <QBoxLayout>
#include <QList>
#include <QObject>
#include <QWidget>
#include <cstddef>

ResultsRequestDetailsDialog::ResultsRequestDetailsDialog( TDResults* res,
                                                          bool request,
                                                          QWidget* parent ) :
    QObject( parent ), _res(res), _request(request){}

int ResultsRequestDetailsDialog::exec(){

  auto* dialog = new QDialog();
  dialog->setWindowTitle( "TD results details" );
  auto* layoutMain = new QVBoxLayout();
  dialog->setLayout( layoutMain );

  // sha1Digest
  auto* sha1Lay = new QHBoxLayout();
  layoutMain->addLayout( sha1Lay );
  auto* sha1Label = new QLabel( "SHA1 Digest", dialog );
  sha1Lay->addWidget( sha1Label );
  auto* sha1Form = new QLineEdit(QString::fromStdString(_res->sha1Digest()),
                                      dialog);
  sha1Lay->addWidget( sha1Form );
  sha1Form->setEnabled( false );

  // Title
  auto* titleLay = new QHBoxLayout();
  layoutMain->addLayout( titleLay );
  auto* titleLabel = new QLabel( "Title", dialog );
  titleLay->addWidget( titleLabel );
  auto* titleForm = new QLineEdit( QString::fromStdString(_res->title()),
                                        dialog);
  titleLay->addWidget( titleForm );
  titleForm->setEnabled( false );

  // Description
  auto* descBox = new QGroupBox( "Description", dialog );
  layoutMain->addWidget( descBox );
  auto* descLay = new QVBoxLayout();
  descBox->setLayout( descLay );
  auto* descForm = new QTextEdit( QString::fromStdString(_res->description()),
                                       dialog );
  descLay->addWidget( descForm );
  descForm->setFixedHeight(80);
//  descForm->setMaximumSize(200, 150);

  // Stored data table
  dataTable = new QTableWidget();
  layoutMain->addWidget( dataTable );
  dataTable->setColumnCount( _request ? 4 : 5 );
  dataTable->setRowCount( static_cast<int>(_res->dataExists().size()) );
  QList<QString> labelList;
  // Column 0
  if ( _request )
    labelList.push_back( QString("Request") );
  else
    labelList.push_back( QString("Exists") );
  // Column 1
  labelList.push_back( QString("Variable name") );
  // Column 2
  labelList.push_back( QString("Units") );
  // Column 3
  labelList.push_back( QString("El. extId") );
  if ( !_request )
    // Column 4
    labelList.push_back( QString("Data count") );
  auto* labels = new QStringList( labelList );
  dataTable->setHorizontalHeaderLabels( *labels );
  dataTable->verticalHeader()->hide();
  dataTable->setSelectionMode( QAbstractItemView::SingleSelection );
  dataTable->setEditTriggers( QAbstractItemView::DoubleClicked );
  dataTable->setSelectionBehavior( QAbstractItemView::SelectItems );

  for ( size_t k = 0 ; k != _res->dataExists().size(); ++k ){
    QTableWidgetItem* existsItem = nullptr;
    existsItem = new QTableWidgetItem();
    existsItem->setCheckState( _res->dataExists().at(k) ? Qt::Checked : Qt::Unchecked);
    if ( !_request )
      existsItem->setFlags( Qt::ItemIsSelectable );
//    else // _request
//    existsItem->setFlags( Qt::ItemIsEditable );
    dataTable->setItem( static_cast<int>(k), 0, existsItem );

    QTableWidgetItem* nameItem = nullptr;
    nameItem = new QTableWidgetItem( QString::fromStdString( _res->names().at(k)) );
    nameItem->setFlags( Qt::ItemIsSelectable );
    dataTable->setItem( static_cast<int>(k), 1, nameItem );

    QTableWidgetItem* unitItem = nullptr;
    unitItem = new QTableWidgetItem( QString::fromStdString( _res->units().at(k)) );
    unitItem->setFlags( Qt::ItemIsSelectable );
    dataTable->setItem( static_cast<int>(k), 2, unitItem );

    QTableWidgetItem* extIdItem = nullptr;
    extIdItem = new QTableWidgetItem( QString::number(_res->identifiers().at(k).extId) );
    extIdItem->setFlags( Qt::ItemIsSelectable );
    dataTable->setItem( static_cast<int>(k), 3, extIdItem );

    if ( !_request ){
      QTableWidgetItem* dataCountItem = nullptr;
      dataCountItem = new QTableWidgetItem( QString::number( _res->data().at(k).size()) );
      dataCountItem->setFlags( Qt::ItemIsSelectable );
      dataTable->setItem( static_cast<int>(k), 4, dataCountItem );
    }
  }
  dataTable->resizeColumnsToContents();

  // (De-)select all
  auto* selectLay = new QHBoxLayout();
  // De-select button layout showing only when in _request mode
  if ( _request )
    layoutMain->addLayout( selectLay );
  auto* selectBut = new QPushButton("Select all");
  selectLay->addWidget( selectBut );
  connect(selectBut, &QPushButton::clicked, this, &ResultsRequestDetailsDialog::selectAll);
  auto* deselectBut = new QPushButton("Deselect all");
  selectLay->addWidget( deselectBut );
  connect(deselectBut, &QPushButton::clicked, this, &ResultsRequestDetailsDialog::deselectAll);

  // Description
  auto* footerBox = new QGroupBox( "Footer", dialog );
  layoutMain->addWidget( footerBox );
  auto* footerLay = new QVBoxLayout();
  footerBox->setLayout( footerLay );
  auto* footerForm = new QTextEdit( QString::fromStdString(_res->footer()),
                                       dialog );
  footerLay->addWidget( footerForm );
  footerForm->setFixedHeight(80);

  // Buttons
  auto* layoutButtons = new QHBoxLayout();
  layoutMain->addLayout( layoutButtons );
  auto* ok = new QPushButton("Ok");
  layoutButtons->addWidget( ok );
  dialog->connect(ok, &QPushButton::clicked, dialog, &QDialog::accept);
  auto* cancel = new QPushButton("Cancel");
  layoutButtons->addWidget( cancel );
  dialog->connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);

  if( dialog->exec() ){
    // Dialog executed properly
//    _res->set_title();
    _res->set_description( descForm->toPlainText().toStdString() );
    _res->set_footer( footerForm->toPlainText().toStdString() );
    if ( _request )
      for ( size_t k = 0 ; k != _res->dataExists().size() ; ++k )
        _res->set_dataExists(k, (dataTable->item(static_cast<int>(k),0)->checkState()==Qt::Checked));
    return 0;
  } else {
    // Dialog cancelled or not executed correctly
    return 1;
  }

  return 0;
}

void ResultsRequestDetailsDialog::selectAll(){
  for ( int k = 0 ; k != dataTable->rowCount() ; ++k )
    dataTable->item( k,0 )->setCheckState( Qt::Checked );
  return;
}

void ResultsRequestDetailsDialog::deselectAll(){
  // Note: skips first row; usually time
  for ( int k = 1 ; k != dataTable->rowCount() ; ++k )
    dataTable->item( k,0 )->setCheckState( Qt::Unchecked );
  return;
}
