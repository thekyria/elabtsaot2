
#ifndef POWERFLOWEDITOR_H
#define POWERFLOWEDITOR_H

#include <QSplitter>
#include <QObject>
#include <QWidget>

namespace elabtsaot{

class Powersystem;
class SSEngine;
class TabularPowersystemEditor;

class PowerFlowEditor : public QSplitter {

  Q_OBJECT

 public:

  PowerFlowEditor( Powersystem*& pws, SSEngine* const& sse, QWidget* parent = nullptr);
  ~PowerFlowEditor() override = default;

 public slots:

  void updt();
  void resetPowersystemState();
  void calculateYSlot() const;
  void powerFlowPowersystemSlot() const;
  void logPowerFlowResultsSlot();

 private:

  static int logPowerFlowDialog(bool* toConsole, QString& filename);

  Powersystem*& _pws;
  SSEngine* const& _sse;
  TabularPowersystemEditor* _tbl;

};

} // end of namespace elabtsaot

#endif // POWERFLOWEDITOR_H
