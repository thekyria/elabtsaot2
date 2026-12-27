/*!
\file aboutdialog.h
\brief Definition file for class AboutDialog

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federale de Lausanne
*/

#ifndef ABOUTDIALOG_H
#define ABOUTDIALOG_H

#include <QDialog>

class QWidget;

namespace elabtsaot{

//! "Help > About": the versions, the license and the third-party notices
class AboutDialog : public QDialog {

 public:

  explicit AboutDialog(QWidget* parent = nullptr);

};

} // end of namespace elabtsaot

#endif // ABOUTDIALOG_H
