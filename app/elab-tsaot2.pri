# Everything the application and its tests share: resources, include
# paths, every source file except main.cpp, and the libraries.
# Included by elab-tsaot2.pro and tests/tests.pro, after
# elabtsaot2config.pri.

#----------------- Resources -----------------
RESOURCES += \
  $$ELABTSAOT2_ROOT/resources/elab-tsaot2.qrc


#----------------- Include paths -----------------
INCLUDEPATH += \
  $$ELABTSAOT2_ROOT/ \
  $$ELABTSAOT2_ROOT/auxiliary \
  $$ELABTSAOT2_ROOT/auxiliary/sha1 \
  $$ELABTSAOT2_ROOT/powersystem \
  $$ELABTSAOT2_ROOT/powersystem/pwsmodel \
  $$ELABTSAOT2_ROOT/importer_exporter \
  $$ELABTSAOT2_ROOT/ss_analysis \
  $$ELABTSAOT2_ROOT/td_simulation \
  $$ELABTSAOT2_ROOT/emulator_hw \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model \
  $$ELABTSAOT2_ROOT/emulator_hw/powersystem_model \
  $$ELABTSAOT2_ROOT/td_simulation/scenarios \
  $$ELABTSAOT2_ROOT/gui \
  $$ELABTSAOT2_ROOT/gui/auxiliary \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystem_model \
  $$ELABTSAOT2_ROOT/gui/ssanalysis_editor \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor \
  $$ELABTSAOT2_ROOT/gui/scenario_editor \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor \
  $$ELABTSAOT2_ROOT/gui/console \


DEPENDPATH += \
  $$ELABTSAOT2_ROOT/ \
  $$ELABTSAOT2_ROOT/auxiliary \
  $$ELABTSAOT2_ROOT/auxiliary/sha1 \
  $$ELABTSAOT2_ROOT/powersystem \
  $$ELABTSAOT2_ROOT/powersystem/pwsmodel \
  $$ELABTSAOT2_ROOT/importer_exporter \
  $$ELABTSAOT2_ROOT/ss_analysis \
  $$ELABTSAOT2_ROOT/td_simulation \
  $$ELABTSAOT2_ROOT/emulator_hw \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model \
  $$ELABTSAOT2_ROOT/emulator_hw/powersystem_model \
  $$ELABTSAOT2_ROOT/td_simulation/scenarios \
  $$ELABTSAOT2_ROOT/gui \
  $$ELABTSAOT2_ROOT/gui/auxiliary \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystem_model \
  $$ELABTSAOT2_ROOT/gui/ssanalysis_editor \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor \
  $$ELABTSAOT2_ROOT/gui/scenario_editor \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor \
  $$ELABTSAOT2_ROOT/gui/console \


#------------------ Source files -----------------
SOURCES += \
  $$ELABTSAOT2_ROOT/auxiliary/sha1/sha1.cpp \
  $$ELABTSAOT2_ROOT/auxiliary/auxiliary.cpp \
  $$ELABTSAOT2_ROOT/auxiliary/graph.cpp \
  $$ELABTSAOT2_ROOT/auxiliary/physics.cpp \
  $$ELABTSAOT2_ROOT/auxiliary/propertyholder.cpp \
  $$ELABTSAOT2_ROOT/powersystem/powersystem.cpp \
  $$ELABTSAOT2_ROOT/powersystem/load.cpp \
  $$ELABTSAOT2_ROOT/powersystem/generator.cpp \
  $$ELABTSAOT2_ROOT/powersystem/bus.cpp \
  $$ELABTSAOT2_ROOT/powersystem/branch.cpp \
  $$ELABTSAOT2_ROOT/powersystem/pwsmodel/pwsmodel.cpp \
  $$ELABTSAOT2_ROOT/importer_exporter/importerexporter.cpp \
  $$ELABTSAOT2_ROOT/importer_exporter/powersystemxmlhandler.cpp \
  $$ELABTSAOT2_ROOT/importer_exporter/schematicxmlhandler.cpp \
  $$ELABTSAOT2_ROOT/importer_exporter/mappingxmlhandler.cpp \
  $$ELABTSAOT2_ROOT/importer_exporter/scenariosetxmlhandler.cpp \
  $$ELABTSAOT2_ROOT/importer_exporter/calibrationxmlhandler.cpp \
  $$ELABTSAOT2_ROOT/importer_exporter/xmlstreamhandler.cpp \
  \
  $$ELABTSAOT2_ROOT/ss_analysis/ssengine.cpp \
  $$ELABTSAOT2_ROOT/ss_analysis/ssutils.cpp \
  $$ELABTSAOT2_ROOT/ss_analysis/moteurrenard.cpp \
  $$ELABTSAOT2_ROOT/ss_analysis/moteurlapack.cpp \
  \
  $$ELABTSAOT2_ROOT/td_simulation/tdengine.cpp \
  $$ELABTSAOT2_ROOT/td_simulation/tdresults.cpp \
  $$ELABTSAOT2_ROOT/td_simulation/tdresultsidentifier.cpp \
  $$ELABTSAOT2_ROOT/td_simulation/tdresultsbank.cpp \
  $$ELABTSAOT2_ROOT/td_simulation/simulator_sw.cpp \
  $$ELABTSAOT2_ROOT/td_simulation/scenarios/scenario.cpp \
  $$ELABTSAOT2_ROOT/td_simulation/scenarios/event.cpp \
  $$ELABTSAOT2_ROOT/td_simulation/scenarios/scenarioset.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/tdemulator.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/moteurfengtian.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/emulator.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/encoder.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/slice.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/sliceanalog.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/slicedigital.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/potentiometer.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/dac.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/node.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/emulatorbranch.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/emulatorhw.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/atom.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/gpfpqpipeline.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/gpfslackpipeline.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/tdgeneratorpipeline.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/tdconstzloadpipeline.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/tdconstploadpipeline.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/tdconstiloadpipeline.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/pipeline.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/powersystem_model/pwsmappermodel.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/powersystem_model/pwsmappermodelelement.cpp \
  $$ELABTSAOT2_ROOT/emulator_hw/usbfpgainterface.cpp \
  \
  $$ELABTSAOT2_ROOT/gui/mainwindow.cpp \
  $$ELABTSAOT2_ROOT/gui/sidepane.cpp \
  $$ELABTSAOT2_ROOT/gui/auxiliary/guiauxiliary.cpp \
  $$ELABTSAOT2_ROOT/gui/auxiliary/propertydialog.cpp \
  $$ELABTSAOT2_ROOT/gui/console/console.cpp \
  $$ELABTSAOT2_ROOT/gui/console/qdebugstream.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystemeditor.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/schematicviewer.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/schematicmover.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/schematiceditor.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/tabularpowersysteminterface.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/tabularpowersystemview.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/tabularpowersystemeditor.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystemeditordialogs.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystem_model/pwsschematicmodel.cpp \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystem_model/pwsschematicmodelelement.cpp \
  $$ELABTSAOT2_ROOT/gui/ssanalysis_editor/ssanalysiseditor.cpp \
  $$ELABTSAOT2_ROOT/gui/ssanalysis_editor/powerfloweditor.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/slicewidget.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/mapperslicewidget.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/mapperemulatoreditor.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/mappereditor.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fitterslicewidget.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fitterslicetab.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fitteremutab.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fitteremulatoreditor.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fittereditor.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/tabularmapperinterface.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/tabularmapperview.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/tabularmappereditor.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/nodedialog.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/emulatorbranchdialog.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/calibrationeditor.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/communicationeditor.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/auxiliaryeditor.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/rawwritetodevicedialog.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/rawreadfromdevicedialog.cpp \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/logencodingdialog.cpp \
  $$ELABTSAOT2_ROOT/gui/scenario_editor/scenarioeditor.cpp \
  $$ELABTSAOT2_ROOT/gui/scenario_editor/autogeneratescenariosdialog.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/tdanalysiseditor.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsrequesteditor.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsbankeditor.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/plotpropertiesdialog.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/deletecurvedialog.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/curvepropertiesdialog.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/tdanalysiseditordialogs.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsrequestdialog.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsrequestdetailsdialog.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsvisualizationeditor.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsdbbrowser.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/addplotdialog.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/gtdaeditor.cpp \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/gtdaviewer.cpp \


#------------------ Header files -----------------
HEADERS += \
  $$ELABTSAOT2_ROOT/mainpage.h \
  $$ELABTSAOT2_ROOT/logger.h \
  $$ELABTSAOT2_ROOT/auxiliary/precisiontimer.h \
  $$ELABTSAOT2_ROOT/auxiliary/auxiliary.h \
  $$ELABTSAOT2_ROOT/auxiliary/graph.h \
  $$ELABTSAOT2_ROOT/auxiliary/sha1/sha1.h \
  $$ELABTSAOT2_ROOT/auxiliary/physics.h \
  $$ELABTSAOT2_ROOT/auxiliary/property.h \
  $$ELABTSAOT2_ROOT/auxiliary/property_t.h \
  $$ELABTSAOT2_ROOT/auxiliary/propertyholder.h \
  $$ELABTSAOT2_ROOT/powersystem/powersystem.h \
  $$ELABTSAOT2_ROOT/powersystem/load.h \
  $$ELABTSAOT2_ROOT/powersystem/generator.h \
  $$ELABTSAOT2_ROOT/powersystem/bus.h \
  $$ELABTSAOT2_ROOT/powersystem/branch.h \
  $$ELABTSAOT2_ROOT/powersystem/pwsmodel/pwsmodel.h \
  $$ELABTSAOT2_ROOT/powersystem/pwsmodel/pwsmodelelement.h \
  $$ELABTSAOT2_ROOT/importer_exporter/importerexporter.h \
  $$ELABTSAOT2_ROOT/importer_exporter/powersystemxmlhandler.h \
  $$ELABTSAOT2_ROOT/importer_exporter/schematicxmlhandler.h \
  $$ELABTSAOT2_ROOT/importer_exporter/mappingxmlhandler.h \
  $$ELABTSAOT2_ROOT/importer_exporter/scenariosetxmlhandler.h \
  $$ELABTSAOT2_ROOT/importer_exporter/calibrationxmlhandler.h \
  $$ELABTSAOT2_ROOT/importer_exporter/xmlstreamhandler.h \
  \
  $$ELABTSAOT2_ROOT/ss_analysis/ssengine.h \
  $$ELABTSAOT2_ROOT/ss_analysis/ssutils.h \
  $$ELABTSAOT2_ROOT/ss_analysis/moteurrenard.h \
  $$ELABTSAOT2_ROOT/ss_analysis/moteurlapack.h \
  \
  $$ELABTSAOT2_ROOT/td_simulation/tdengine.h \
  $$ELABTSAOT2_ROOT/td_simulation/tdresults.h \
  $$ELABTSAOT2_ROOT/td_simulation/tdresultsidentifier.h \
  $$ELABTSAOT2_ROOT/td_simulation/tdresultsbank.h \
  $$ELABTSAOT2_ROOT/td_simulation/simulator_sw.h \
  $$ELABTSAOT2_ROOT/td_simulation/scenarios/scenario.h \
  $$ELABTSAOT2_ROOT/td_simulation/scenarios/event.h \
  $$ELABTSAOT2_ROOT/td_simulation/scenarios/scenarioset.h \
  $$ELABTSAOT2_ROOT/emulator_hw/tdemulator.h \
  $$ELABTSAOT2_ROOT/emulator_hw/moteurfengtian.h \
  $$ELABTSAOT2_ROOT/emulator_hw/emulator.h \
  $$ELABTSAOT2_ROOT/emulator_hw/encoder.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/slice.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/sliceanalog.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/slicedigital.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/potentiometer.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/dac.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/node.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/emulatorbranch.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/emulatorhw.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/atom.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/gpfpqpipeline.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/gpfslackpipeline.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/tdgeneratorpipeline.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/tdconstzloadpipeline.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/tdconstploadpipeline.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/tdconstiloadpipeline.h \
  $$ELABTSAOT2_ROOT/emulator_hw/hardware_model/pipeline.h \
  $$ELABTSAOT2_ROOT/emulator_hw/powersystem_model/pwsmappermodel.h \
  $$ELABTSAOT2_ROOT/emulator_hw/powersystem_model/pwsmappermodelelement.h \
  $$ELABTSAOT2_ROOT/emulator_hw/usbfpgainterface.h \
  \
  $$ELABTSAOT2_ROOT/gui/mainwindow.h \
  $$ELABTSAOT2_ROOT/gui/sidepane.h \
  $$ELABTSAOT2_ROOT/gui/auxiliary/guiauxiliary.h \
  $$ELABTSAOT2_ROOT/gui/auxiliary/qwtcompat.h \
  $$ELABTSAOT2_ROOT/gui/auxiliary/propertydialog.h \
  $$ELABTSAOT2_ROOT/gui/console/console.h \
  $$ELABTSAOT2_ROOT/gui/console/qdebugstream.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystemeditor.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/schematicviewer.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/schematicmover.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/schematiceditor.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/tabularpowersysteminterface.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/tabularpowersystemview.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/tabularpowersystemeditor.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystemeditordialogs.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystem_model/pwsschematicmodel.h \
  $$ELABTSAOT2_ROOT/gui/powersystem_editor/powersystem_model/pwsschematicmodelelement.h \
  $$ELABTSAOT2_ROOT/gui/ssanalysis_editor/ssanalysiseditor.h \
  $$ELABTSAOT2_ROOT/gui/ssanalysis_editor/powerfloweditor.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/slicewidget.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/mapperslicewidget.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/mapperemulatoreditor.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/mappereditor.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fitterslicewidget.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fitterslicetab.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fitteremutab.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fittereditor.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/fitteremulatoreditor.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/tabularmapperinterface.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/tabularmapperview.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/tabularmappereditor.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/nodedialog.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/emulatorbranchdialog.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/calibrationeditor.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/communicationeditor.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/auxiliaryeditor.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/rawwritetodevicedialog.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/rawreadfromdevicedialog.h \
  $$ELABTSAOT2_ROOT/gui/emulator_hw_editor/logencodingdialog.h \
  $$ELABTSAOT2_ROOT/gui/scenario_editor/scenarioeditor.h \
  $$ELABTSAOT2_ROOT/gui/scenario_editor/autogeneratescenariosdialog.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/tdanalysiseditor.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsrequesteditor.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsbankeditor.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/plotpropertiesdialog.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/deletecurvedialog.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/curvepropertiesdialog.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/tdanalysiseditordialogs.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsrequestdialog.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsrequestdetailsdialog.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsvisualizationeditor.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/resultsdbbrowser.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/addplotdialog.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/tdresultsplotproperties.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/gtdaeditor.h \
  $$ELABTSAOT2_ROOT/gui/tdanalysis_editor/gtdaviewer.h \


#------------------ LIBRARIES ------------------
# Each library below is found in the compiler's default locations, unless
# its *_PATH variable is set (see elabtsaot2config.pri).

# CyUSB ------------------
# The link to the emulator hardware. Off by default: build with
# "qmake CONFIG+=cyusb" to enable it. Needs Windows. cyusb/lib/CyUSB.dll is
# a 32-bit DLL; for a 64-bit build, set CYUSB_PATH to a folder with include/
# and a 64-bit lib/CyUSB.dll and CyUSB.lib built from cyusb/ (see README).
# Without CONFIG+=cyusb, the hardware calls report that no USB support was
# built in.
cyusb {
  !win32: error( "CONFIG+=cyusb is only supported on Windows." )
  isEmpty( CYUSB_PATH ): CYUSB_PATH = $$ELABTSAOT2_ROOT/../cyusb
  DEFINES += ELABTSAOT2_CYUSB
  INCLUDEPATH += $$CYUSB_PATH/include
  CONFIG( debug, debug|release ) {
    LIBS += -L$$CYUSB_PATH/lib -lCyUSBd
  } else {
    LIBS += -L$$CYUSB_PATH/lib -lCyUSB
  }
}

# Qwt ------------------
isEmpty( QWT_PATH ) {
  # Use the qwt.prf feature file installed with Qwt (Linux distributions,
  # MSYS2)
  CONFIG += qwt
  # MSYS2's qwt.prf adds an MSYS-style include path (/ucrt64/...) that the
  # native compiler cannot resolve, so add the real one
  # (include/qt5/qwt-qt5 for Qt 5, include/qwt-qt6 for Qt 6)
  QWT_MSYS2_HEADERS = $$[QT_INSTALL_HEADERS]/qwt-qt5 \
                      $$[QT_INSTALL_PREFIX]/include/qwt-qt$${QT_MAJOR_VERSION}
  for( dir, QWT_MSYS2_HEADERS ) {
    exists( $$dir/qwt.h ) {
      INCLUDEPATH += $$dir
    }
  }
} else {
  DEFINES *= QWT_DLL
  QT *= svg
  INCLUDEPATH += $$QWT_PATH/include
  CONFIG( debug, debug|release ) {
    LIBS += -L$$QWT_PATH/lib -lqwtd
  } else {
    LIBS += -L$$QWT_PATH/lib -lqwt
  }
}

# Boost -----------------
# BOOST_LIB_SUFFIX covers library name tags, e.g. "-mt" on MSYS2
!isEmpty( BOOST_PATH ) {
  INCLUDEPATH += $$BOOST_PATH
  LIBS += -L$$BOOST_PATH/lib
}
LIBS += -lboost_timer$${BOOST_LIB_SUFFIX}
CONFIG( release, debug|release ) {
  DEFINES += NDEBUG
  DEFINES += BOOST_UBLAS_NDEBUG
  DEFINES += BOOST_UBLAS_CHECK_FALSE
}

# LAPACK -----------------
!isEmpty( LAPACK_PATH ) {
  LIBS += -L$$LAPACK_PATH/lib
}
LIBS += -llapack -lblas

# libxml2 -----------------
# Validates imported XML files against the schemas in resources/xml/schemas
isEmpty( LIBXML2_PATH ) {
  CONFIG += link_pkgconfig
  PKGCONFIG += libxml-2.0
} else {
  INCLUDEPATH += $$LIBXML2_PATH/include/libxml2
  LIBS += -L$$LIBXML2_PATH/lib -lxml2
}


#------------------  EXTRA CONFIGURATION ------------------
# Disable spies
nospies{
  DEFINES += BUILD_NOSPIES
}
