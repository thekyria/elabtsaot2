/*!
\file usagestatsdialog.h
\brief Definition file for class UsageStatsDialog

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federale de Lausanne
*/

#ifndef USAGESTATSDIALOG_H
#define USAGESTATSDIALOG_H

#include <QDialog>
#include <QObject>

class QWidget;

namespace elabtsaot{

//! Says what usage statistics are collected, and lets the user turn them off
/*!
  Shown when the application starts, until the user has closed it once, and by
  "Help > Usage statistics". Closing it without pressing a button leaves the
  statistics as they are, which at first is on.
*/
class UsageStatsDialog : public QDialog {
  Q_OBJECT

 public:

  explicit UsageStatsDialog(bool on, QWidget* parent = nullptr);

 signals:

  //! The dialog was closed; \param on whether to count
  void answered(bool on);

};

} // end of namespace elabtsaot

#endif // USAGESTATSDIALOG_H
