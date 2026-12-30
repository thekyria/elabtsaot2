/*!
\file crashreportsdialog.h
\brief Definition file for class CrashReportsDialog

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federale de Lausanne
*/

#ifndef CRASHREPORTSDIALOG_H
#define CRASHREPORTSDIALOG_H

#include <QDialog>
#include <QObject>

class QWidget;

namespace elabtsaot{

//! Asks whether to send crash reports, and says what they contain
/*!
  Shown when the application starts, until the user answers, and by "Help >
  Crash reports". Closing it without an answer changes nothing.
*/
class CrashReportsDialog : public QDialog {
  Q_OBJECT

 public:

  //! What the user answered before
  enum class Answer { NONE, SEND, DO_NOT_SEND };

  explicit CrashReportsDialog(Answer before, QWidget* parent = nullptr);

 signals:

  //! The user chose to send crash reports, or not to
  void answered(bool send);

};

} // end of namespace elabtsaot

#endif // CRASHREPORTSDIALOG_H
