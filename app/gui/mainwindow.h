/*!
\file mainwindow.h
\brief Definition file for class MainWindow

This class is part of the elab-tsaot project in the Electronics Laboratory of
the Ecole Polytechnique Federal de Lausanne.

\author Fragkiskos Koufogiannis, fkoufis at gmail dot _com
\author Theodoros Kyriakidis, thekyria at gmail dot _com, Electronics Laboratory
EPFL
*/

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QObject>
class QStackedWidget;

namespace elabtsaot{

class Powersystem;
class PwsSchematicModel;
class Emulator;
class SSEngine;
class MoteurRenard;
class MoteurLapack;
class MoteurFengtian;
class TDEngine;
class TDEmulator;
class Simulator_sw;
class ScenarioSet;
class TDResultsBank;

class SidePane;
class Console;
class UsageStats;
class PowersystemEditor;
class SSAnalysisEditor;
class ScenarioEditor;
class TDAnalysisEditor;

class CommunicationEditor;
class CalibrationEditor;
class MapperEditor;
class FitterEditor;
class AuxiliaryEditor;

class MainWindow : public QMainWindow{

  Q_OBJECT

 public:

  MainWindow( Powersystem*& pws,
              Emulator* emu,
              SSEngine*& sse,
              MoteurRenard* sse_mrn,
              MoteurLapack* sse_mlp,
              MoteurFengtian* sse_fen,
              TDEngine*& tde,
              TDEmulator* tde_hwe,
              Simulator_sw*& tde_swe,
              ScenarioSet* scs,
              TDResultsBank* trb );
  ~MainWindow() override;
  MainWindow(MainWindow const&) = delete;
  MainWindow& operator=(MainWindow const&) = delete;

  ScenarioEditor* sce();
  UsageStats* usageStats();

 public slots:

  void showSplash();                //!< Show the splash screen
  void showCrashReports();          //!< Ask whether to send crash reports
  void showUsageStats();            //!< Tell about the usage statistics
  void showPowersystem();           //!< Show the network editor
  void showSSAnalysis();            //!< Show the Steady State Analysis editor
  void showScenarios();             //!< Show the scenarios editor
  void showTDAnalysis();            //!< Show the analysis editor

  void showCommunication();         //!< Show the communication editor
  void showCalibration();           //!< Show the calibration editor
  void showMapper();                //!< Show the mapper editor
  void showFitter();                //!< Show the fitter editor
  void showAuxiliary();             //!< Show the auxiliary editor

  void loadSlot();
  void importPowersystemSlot();
  void importSchematicSlot();
  void importMappingSlot();
  void importScenarioSetSlot();
  void importCalibrationSlot();
  void exportPowersystemSlot();
  void exportSchematicSlot();
  void exportMappingSlot();
  void exportScenarioSetSlot();
  void exportCalibrationSlot();

  void usbChangedSlot();
  void emuChangedSlot(bool complete);

 private:

  //! Pointers to backend classes
  //@{
  Powersystem*& _pws;
  Emulator* _emu;
  ScenarioSet* _scs;
  //@}


  void importPowersystem( QString const& filename );
  void importSchematic( QString const& filename );
  void importMapping( QString const& filename );
  void importScenarioSet( QString const& filename );
  void importCalibrationValues( QString const& filename );

  void showView(int index, char const* name); //!< Show and count a view

  UsageStats* _usage;         //!< counts which views are opened

  //! Pointers to frontend classes
  QStackedWidget* topStack;
  SidePane* _sip;             //!< ptr to the sidepane
  Console* _con;              //!< ptr to the console
  PowersystemEditor* _net;    //!< ptr to the network editor
  SSAnalysisEditor* _ssAnl;   //!< ptr to the ss analysis editor

  ScenarioEditor* _sce;       //!< ptr to the scenario editor
  TDAnalysisEditor* _tdAnl;   //!< ptr to the td analysis editor

  CommunicationEditor* _com;  //!< ptr to the communication editor
  CalibrationEditor* _cal;    //!< ptr to the calibration editor
  MapperEditor* _map;         //!< ptr to the mapper editor
  FitterEditor* _fit;         //!< ptr to the fitter editor
  AuxiliaryEditor* _aux;      //!< ptr to the auxiliary editos

};

} // end of namespace elabtsaot

#endif // MAINWINDOW_H
