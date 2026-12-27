
#include "rawreadfromdevicedialog.h"
using namespace elabtsaot;

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSpinBox>
#include <QPushButton>
#include <QFormLayout>
#include <QFileDialog>
#include <QLineEdit>
#include <QLabel>
#include <QComboBox>
#include <QBoxLayout>
#include <QDir>
#include <QIcon>
#include <QObject>
#include <QVariant>
#include <QWidget>
#include <cstddef>
#include <string>

using std::string;

RawReadFromDeviceDialog::RawReadFromDeviceDialog( size_t deviceCount,
                                                  size_t& devId,
                                                  unsigned int& startAddress,
                                                  size_t& wordCount,
                                                  int& target,
                                                  string& mode,
                                                  string& fname,
                                                  QWidget* parent ) :
    QObject( parent ),
    _deviceCount(deviceCount),
    _devId(devId),
    _startAddress(startAddress),
    _wordCount(wordCount),
    _target(target),
    _mode(mode),
    _fname(fname){

  _targetOptions[RawReadFromDeviceDialogTarget_toConsole] = "To console";
  _targetOptions[RawReadFromDeviceDialogTarget_toFile] = "To file";

  _modeOptions[RawReadFromDeviceDialogMode_none] = "none";
  _modeOptions[RawReadFromDeviceDialogMode_dec] = "dec";
  _modeOptions[RawReadFromDeviceDialogMode_hex] = "hex";
  _modeOptions[RawReadFromDeviceDialogMode_both] = "both";
}

int RawReadFromDeviceDialog::exec(){

  // Dialog itself
  auto* dialog = new QDialog();
  dialog->setWindowTitle( "Raw read from device" );
  auto* mainLay = new QVBoxLayout();
  dialog->setLayout( mainLay );

  auto* devIdForm = new QSpinBox( dialog );
  devIdForm->setRange( 0, static_cast<int>(_deviceCount-1) );
  auto* startAddressForm = new QSpinBox( dialog );
  startAddressForm->setRange( 0, 32768 );
  auto* wordCountForm = new QSpinBox( dialog );
  wordCountForm->setRange( 1, 32768 );

  auto* formLay = new QFormLayout();
  mainLay->addLayout( formLay );
  formLay->addRow( "Device:", devIdForm );
  formLay->addRow( "Start address:", startAddressForm );
  formLay->addRow( "Word count:", wordCountForm );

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
          this, &RawReadFromDeviceDialog::targetChanged);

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
  modeCombo->setCurrentIndex(3);

  auto* fnameLay = new QHBoxLayout();
  mainLay->addLayout( fnameLay );
  auto* fnameLabel = new QLabel("Filename");
  fnameLay->addWidget( fnameLabel );
  fnameLine = new QLineEdit();
  fnameLay->addWidget( fnameLine );
  fnameLine->setReadOnly( true );
  fnameBut = new QPushButton();
  fnameLay->addWidget( fnameBut );
  connect(fnameBut, &QPushButton::clicked, this, &RawReadFromDeviceDialog::fnameDialog);

  auto* buttonLay = new QHBoxLayout();
  mainLay->addLayout( buttonLay );
  auto* okb = new QPushButton("OK");
  buttonLay->addWidget( okb );
  dialog->connect(okb, &QPushButton::clicked, dialog, &QDialog::accept);
  auto* cancelb = new QPushButton("Cancel");
  buttonLay->addWidget( cancelb );
  dialog->connect(cancelb, &QPushButton::clicked, dialog, &QDialog::reject);

  // Execute dialog
  if ( dialog->exec() ){
    // Dialog executed properly
    _devId = devIdForm->value();
    _startAddress = startAddressForm->value();
    _wordCount = wordCountForm->value();
    _target = targetCombo->itemData( targetCombo->currentIndex() ).toInt();
    _mode = modeCombo->itemText( modeCombo->currentIndex() ).toStdString();
    _fname = fnameLine->text().toStdString();
    return 0;

  } else {
    // Dialog failed
    return 1;
  }
  return 0;
}

void RawReadFromDeviceDialog::fnameDialog(){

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

void RawReadFromDeviceDialog::targetChanged(int targetId){

  if ( targetCombo->itemData( targetId ).toInt()
       == RawReadFromDeviceDialogTarget_toFile )
    fnameBut->setEnabled( true );
  else
    fnameBut->setEnabled( false );

  return;
}
