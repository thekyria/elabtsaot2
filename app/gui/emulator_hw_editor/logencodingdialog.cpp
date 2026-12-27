
#include "logencodingdialog.h"
using namespace elabtsaot;

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFileDialog>
#include <QSpinBox>
#include <QBoxLayout>
#include <QDir>
#include <QIcon>
#include <QObject>
#include <QVariant>
#include <cstddef>
#include <string>

using std::string;

LogEncodingDialog::LogEncodingDialog( size_t sliceCount,
                                      size_t& sliceId,
                                      int& target,
                                      string& mode,
                                      string& fname ):
    _sliceCount(sliceCount),
    _sliceId(sliceId),
    _target(target),
    _mode(mode),
    _fname(fname){

  _targetOptions[LogEncodingDialogTarget_toConsole] = "To console";
  _targetOptions[LogEncodingDialogTarget_toFile] = "To file";

  _modeOptions[LogEncodingDialogMode_none] = "none";
  _modeOptions[LogEncodingDialogMode_dec] = "dec";
  _modeOptions[LogEncodingDialogMode_hex] = "hex";
  _modeOptions[LogEncodingDialogMode_both] = "both";
}

int LogEncodingDialog::exec(){

  auto* dialog = new QDialog();
  dialog->setWindowTitle( "Log encoding" );
  auto* mainLay = new QVBoxLayout();
  dialog->setLayout( mainLay );

  auto* sliceLay = new QHBoxLayout();
  mainLay->addLayout( sliceLay );
  auto* sliceLabel = new QLabel("Slice id");
  sliceLay->addWidget( sliceLabel );
  auto* sliceForm = new QSpinBox();
  sliceLay->addWidget( sliceForm );
  sliceForm->setRange( 0, static_cast<int>(_sliceCount-1) );

  auto* targetLay = new QHBoxLayout();
  mainLay->addLayout( targetLay );
  auto* targetLabel = new QLabel("Log target");
  targetLay->addWidget( targetLabel );
  targetCombo = new QComboBox();
  targetLay->addWidget( targetCombo );
  for (auto const& targetOption : _targetOptions)
    targetCombo->addItem( QIcon(),
                          QString::fromStdString(targetOption.second),
                          QVariant(targetOption.first) );
  connect(targetCombo, qOverload<int>(&QComboBox::currentIndexChanged),
          this, &LogEncodingDialog::targetChanged);

  auto* modeLay = new QHBoxLayout();
  mainLay->addLayout( modeLay );
  auto* modeLabel = new QLabel("Mode");
  modeLay->addWidget( modeLabel );
  auto* modeCombo = new QComboBox();
  modeLay->addWidget( modeCombo );
  for (auto const& modeOption : _modeOptions)
    modeCombo->addItem( QIcon(),
                        QString::fromStdString(modeOption.second),
                        QVariant(modeOption.first) );

  auto* fnameLay = new QHBoxLayout();
  mainLay->addLayout( fnameLay );
  auto* fnameLabel = new QLabel("Filename");
  fnameLay->addWidget( fnameLabel );
  fnameLine = new QLineEdit();
  fnameLay->addWidget( fnameLine );
  fnameLine->setReadOnly( true );
  fnameBut = new QPushButton();
  fnameLay->addWidget( fnameBut );
  connect(fnameBut, &QPushButton::clicked, this, &LogEncodingDialog::fnameDialog);

  auto* buttonLay = new QHBoxLayout();
  mainLay->addLayout( buttonLay );
  auto* okb = new QPushButton("OK");
  buttonLay->addWidget( okb );
  dialog->connect(okb, &QPushButton::clicked, dialog, &QDialog::accept);
  auto* cancelb = new QPushButton("Cancel");
  buttonLay->addWidget( cancelb );
  dialog->connect(cancelb, &QPushButton::clicked, dialog, &QDialog::reject);

  if ( dialog->exec() ){
    // Dialog executed properly
    _sliceId = sliceForm->value();
    _target = targetCombo->itemData( targetCombo->currentIndex() ).toInt();
//   _mode=_modeOptions[modeCombo->itemData(modeCombo->currentIndex()).toInt()];
    _mode = modeCombo->itemText( modeCombo->currentIndex() ).toStdString();
    _fname = fnameLine->text().toStdString();

    return 0;

  } else {
    // Dialog failed
    return 1;
  }
  return 0;
}

void LogEncodingDialog::fnameDialog(){

  QString const ext("tec");
  QString const caption = QString("Open %0 file to log encoding").arg(ext);
  QString const filter = QString(".%0 files (*.%1)").arg(ext).arg(ext);

  // Get a filename for reading
  QString const fileName = QFileDialog::getSaveFileName( nullptr, caption,
                                                   QDir::current().path(),
                                                   filter);
  if ( !fileName.isNull() ){
    fnameLine->setText( fileName );
  }

  return;
}

void LogEncodingDialog::targetChanged(int targetId){

  if ( targetCombo->itemData( targetId ).toInt()
       == LogEncodingDialogTarget_toFile )
    fnameBut->setEnabled( true );
  else
    fnameBut->setEnabled( false );

  return;
}
