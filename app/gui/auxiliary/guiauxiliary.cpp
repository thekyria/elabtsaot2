
#include "guiauxiliary.h"
using namespace elabtsaot;

#include <QDialog>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLineEdit>
#include <QBoxLayout>
#include <QDir>
#include <QSpinBox>
#include <string>

using std::string;

QString guiauxiliary::askFileName(QString const& ext, bool read){
  QString fileName, caption, filter;
  if( read ){
    // Get a filename for reading
    caption = QString("Open %0 file").arg(ext);
    filter = QString(".%0 files (*.%1)").arg(ext).arg(ext);
    fileName = QFileDialog::getOpenFileName(nullptr, caption, QDir::current().path(), filter);

  } else{
    // Get a filename for writing
    caption = QString("Save %0 file").arg(ext);
    filter = QString(".%0 files (*.%1)").arg(ext).arg(ext);
    fileName = QFileDialog::getSaveFileName(nullptr, caption, QDir::current().path(), filter);
  }
  return fileName;
}

int guiauxiliary::askInt(QString const& title, int& val, int const& min, int const& max){

  QDialog dialog;
  dialog.setWindowTitle(title);
  QVBoxLayout mainLay;
  dialog.setLayout(&mainLay);

  QSpinBox intForm;
  mainLay.addWidget(&intForm);
  intForm.setRange(min,max);
  intForm.setValue(val);

  QHBoxLayout buttonsLay;
  mainLay.addLayout(&buttonsLay);
  QPushButton okBut("Ok");
  buttonsLay.addWidget(&okBut);
  dialog.connect(&okBut, &QPushButton::clicked, &dialog, &QDialog::accept);
  QPushButton cancelBut("Cancel");
  buttonsLay.addWidget(&cancelBut);
  dialog.connect(&cancelBut, &QPushButton::clicked, &dialog, &QDialog::reject);

  bool const ans = dialog.exec();
  if (!ans) // Dialog cancelled or not executed correctly
    return 1;
  val = intForm.value();
  return 0;
}

#include <QLabel>

int guiauxiliary::askString(QString const& title, std::string& v){
  // Dialog itself
  auto* dialog = new QDialog();
  dialog->setWindowTitle(title);
  auto* mainLay = new QVBoxLayout();
  dialog->setLayout(mainLay);

  // String
  auto* stringLay = new QHBoxLayout();
  mainLay->addLayout( stringLay );
  auto* stringLabel = new QLabel("Input string",dialog);
  stringLay->addWidget( stringLabel );
  auto* stringForm = new QLineEdit(QString::fromStdString(v), dialog);
  stringLay->addWidget(stringForm);

  // Buttons
  auto* buttonLay = new QHBoxLayout();
  mainLay->addLayout(buttonLay);
  auto* okb = new QPushButton("OK");
  buttonLay->addWidget(okb);
  dialog->connect(okb, &QPushButton::clicked, dialog, &QDialog::accept);
  auto* cancelb = new QPushButton("Cancel");
  buttonLay->addWidget(cancelb);
  dialog->connect(cancelb, &QPushButton::clicked, dialog, &QDialog::reject);

  // Execute dialog
  if ( dialog->exec() ){
    // Dialog executed properly
    v = stringForm->text().toStdString();
    return 0;
  } else {
    // Dialog failed
    return 2;
  }
  return 0;
}
