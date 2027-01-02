# CMake build of the ELAB-TSAOT2 application and its tests.
#
#   cmake -S app -B build -DCMAKE_BUILD_TYPE=Release
#     [-DELABTSAOT2_QT_VERSION=5] [-DQWT_PATH=...] [-DELABTSAOT2_WERROR=ON]
#     [-DELABTSAOT2_SANITIZE=ON]
#   cmake --build build
#   ctest --test-dir build
#
# Libraries are found in the default locations, or through
# CMAKE_PREFIX_PATH. QWT_PATH points at a Qwt installed from source.
cmake_minimum_required(VERSION 3.19)
project(elab-tsaot2 VERSION 2.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

option(ELABTSAOT2_CYUSB
  "Link CyUSB.dll for the emulator hardware (Windows only)" OFF)
option(BUILD_TESTING "Build the tests in tests/" ON)
option(ELABTSAOT2_WERROR "Treat compiler warnings as errors (CI turns this on)" OFF)
option(ELABTSAOT2_SANITIZE
  "Build with AddressSanitizer and UndefinedBehaviorSanitizer (GCC or Clang, not MinGW)" OFF)
option(ELABTSAOT2_FUZZ
  "Build the fuzzers in fuzz/, with the sanitizers (Clang on Linux)" OFF)
option(ELABTSAOT2_SENTRY
  "Report crashes to Sentry, if the user agrees (Windows with Clang or MSVC)" OFF)
set(ELABTSAOT2_SENTRY_DSN "" CACHE STRING
  "Sentry project key (DSN) to send crash reports to; empty sends nothing")
set(CYUSB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../cyusb" CACHE PATH
  "Folder with include/ and lib/ of CyUSB (with ELABTSAOT2_CYUSB)")
set(QWT_PATH "" CACHE PATH "Qwt installed from source (include/, lib/)")
set(ELABTSAOT2_QT_VERSION "" CACHE STRING
  "Qt major version to build with (5 or 6); empty prefers Qt 6")

#------------------ Dependencies ------------------
if(ELABTSAOT2_QT_VERSION)
  find_package(QT NAMES Qt${ELABTSAOT2_QT_VERSION} REQUIRED COMPONENTS Core)
else()
  find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
endif()
if(QT_VERSION_MAJOR EQUAL 5 AND QT_VERSION VERSION_LESS 5.15)
  message(FATAL_ERROR "elab-tsaot2 needs Qt 5.15 or later.")
endif()
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Xml Svg)
find_package(Qwt REQUIRED)
# Qwt before 6.2 declares '~QwtSeriesStore<T>()', which C++20 forbids. GCC 14
# only warns about it (and not in system headers), Clang accepts it, but
# GCC 13 and older reject it.
if(Qwt_VERSION VERSION_LESS 6.2 AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
   AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 14)
  message(FATAL_ERROR
    "Qwt ${Qwt_VERSION} does not compile as C++20 with GCC "
    "${CMAKE_CXX_COMPILER_VERSION}. Use GCC 14 or later (e.g. "
    "-DCMAKE_CXX_COMPILER=g++-14), Clang, or Qwt 6.2 or later (-DQWT_PATH).")
endif()
# Boost's own CMake package (Boost 1.70 or later); only its headers are used
find_package(Boost REQUIRED CONFIG)
find_package(LAPACK REQUIRED)
# Validates imported XML files against the schemas in resources/xml/schemas
find_package(LibXml2 REQUIRED)

#------------------ Sources ------------------
set(ELABTSAOT2_SOURCES
  auxiliary/auxiliary.cpp
  auxiliary/graph.cpp
  auxiliary/propertyholder.cpp
  auxiliary/versioninfo.cpp
  auxiliary/crashreporter.cpp
  powersystem/powersystem.cpp
  powersystem/load.cpp
  powersystem/generator.cpp
  powersystem/bus.cpp
  powersystem/branch.cpp
  powersystem/pwsmodel/pwsmodel.cpp
  importer_exporter/importerexporter.cpp
  importer_exporter/powersystemxmlhandler.cpp
  importer_exporter/schematicxmlhandler.cpp
  importer_exporter/mappingxmlhandler.cpp
  importer_exporter/scenariosetxmlhandler.cpp
  importer_exporter/calibrationxmlhandler.cpp
  importer_exporter/xmlstreamhandler.cpp
  ss_analysis/ssengine.cpp
  ss_analysis/ssutils.cpp
  ss_analysis/moteurrenard.cpp
  ss_analysis/moteurlapack.cpp
  td_simulation/tdengine.cpp
  td_simulation/tdresults.cpp
  td_simulation/tdresultsidentifier.cpp
  td_simulation/tdresultsbank.cpp
  td_simulation/simulator_sw.cpp
  td_simulation/scenarios/scenario.cpp
  td_simulation/scenarios/event.cpp
  td_simulation/scenarios/scenarioset.cpp
  emulator_hw/tdemulator.cpp
  emulator_hw/moteurfengtian.cpp
  emulator_hw/emulator.cpp
  emulator_hw/encoder.cpp
  emulator_hw/hardware_model/slice.cpp
  emulator_hw/hardware_model/sliceanalog.cpp
  emulator_hw/hardware_model/slicedigital.cpp
  emulator_hw/hardware_model/potentiometer.cpp
  emulator_hw/hardware_model/dac.cpp
  emulator_hw/hardware_model/node.cpp
  emulator_hw/hardware_model/emulatorbranch.cpp
  emulator_hw/hardware_model/emulatorhw.cpp
  emulator_hw/hardware_model/atom.cpp
  emulator_hw/hardware_model/gpfpqpipeline.cpp
  emulator_hw/hardware_model/gpfslackpipeline.cpp
  emulator_hw/hardware_model/tdgeneratorpipeline.cpp
  emulator_hw/hardware_model/tdconstzloadpipeline.cpp
  emulator_hw/hardware_model/tdconstploadpipeline.cpp
  emulator_hw/hardware_model/tdconstiloadpipeline.cpp
  emulator_hw/hardware_model/pipeline.cpp
  emulator_hw/powersystem_model/pwsmappermodel.cpp
  emulator_hw/powersystem_model/pwsmappermodelelement.cpp
  emulator_hw/usbfpgainterface.cpp
  gui/aboutdialog.cpp
  gui/crashreportsdialog.cpp
  gui/mainwindow.cpp
  gui/sidepane.cpp
  gui/auxiliary/guiauxiliary.cpp
  gui/auxiliary/propertydialog.cpp
  gui/console/console.cpp
  gui/console/qdebugstream.cpp
  gui/powersystem_editor/powersystemeditor.cpp
  gui/powersystem_editor/schematicviewer.cpp
  gui/powersystem_editor/schematiceditor.cpp
  gui/powersystem_editor/tabularpowersysteminterface.cpp
  gui/powersystem_editor/tabularpowersystemview.cpp
  gui/powersystem_editor/tabularpowersystemeditor.cpp
  gui/powersystem_editor/powersystemeditordialogs.cpp
  gui/powersystem_editor/powersystem_model/pwsschematicmodel.cpp
  gui/powersystem_editor/powersystem_model/pwsschematicmodelelement.cpp
  gui/ssanalysis_editor/ssanalysiseditor.cpp
  gui/ssanalysis_editor/powerfloweditor.cpp
  gui/emulator_hw_editor/slicewidget.cpp
  gui/emulator_hw_editor/mapperslicewidget.cpp
  gui/emulator_hw_editor/mapperemulatoreditor.cpp
  gui/emulator_hw_editor/mappereditor.cpp
  gui/emulator_hw_editor/fitterslicewidget.cpp
  gui/emulator_hw_editor/fitterslicetab.cpp
  gui/emulator_hw_editor/fitteremulatoreditor.cpp
  gui/emulator_hw_editor/fittereditor.cpp
  gui/emulator_hw_editor/tabularmapperinterface.cpp
  gui/emulator_hw_editor/tabularmapperview.cpp
  gui/emulator_hw_editor/tabularmappereditor.cpp
  gui/emulator_hw_editor/nodedialog.cpp
  gui/emulator_hw_editor/emulatorbranchdialog.cpp
  gui/emulator_hw_editor/calibrationeditor.cpp
  gui/emulator_hw_editor/communicationeditor.cpp
  gui/emulator_hw_editor/auxiliaryeditor.cpp
  gui/emulator_hw_editor/rawwritetodevicedialog.cpp
  gui/emulator_hw_editor/rawreadfromdevicedialog.cpp
  gui/emulator_hw_editor/logencodingdialog.cpp
  gui/scenario_editor/scenarioeditor.cpp
  gui/scenario_editor/autogeneratescenariosdialog.cpp
  gui/tdanalysis_editor/tdanalysiseditor.cpp
  gui/tdanalysis_editor/resultsrequesteditor.cpp
  gui/tdanalysis_editor/resultsbankeditor.cpp
  gui/tdanalysis_editor/plotpropertiesdialog.cpp
  gui/tdanalysis_editor/deletecurvedialog.cpp
  gui/tdanalysis_editor/curvepropertiesdialog.cpp
  gui/tdanalysis_editor/tdanalysiseditordialogs.cpp
  gui/tdanalysis_editor/resultsrequestdialog.cpp
  gui/tdanalysis_editor/resultsrequestdetailsdialog.cpp
  gui/tdanalysis_editor/resultsvisualizationeditor.cpp
  gui/tdanalysis_editor/resultsdbbrowser.cpp
  gui/tdanalysis_editor/addplotdialog.cpp
  gui/tdanalysis_editor/gtdaeditor.cpp
  gui/tdanalysis_editor/gtdaviewer.cpp
)

set(ELABTSAOT2_HEADERS
  mainpage.h
  logger.h
  auxiliary/precisiontimer.h
  auxiliary/auxiliary.h
  auxiliary/graph.h
  auxiliary/physics.h
  auxiliary/property.h
  auxiliary/property_t.h
  auxiliary/propertyholder.h
  auxiliary/ublascompat.h
  auxiliary/versioninfo.h
  auxiliary/crashreporter.h
  powersystem/powersystem.h
  powersystem/load.h
  powersystem/generator.h
  powersystem/bus.h
  powersystem/branch.h
  powersystem/pwsmodel/pwsmodel.h
  powersystem/pwsmodel/pwsmodelelement.h
  importer_exporter/importerexporter.h
  importer_exporter/powersystemxmlhandler.h
  importer_exporter/schematicxmlhandler.h
  importer_exporter/mappingxmlhandler.h
  importer_exporter/scenariosetxmlhandler.h
  importer_exporter/calibrationxmlhandler.h
  importer_exporter/xmlstreamhandler.h
  ss_analysis/ssengine.h
  ss_analysis/ssutils.h
  ss_analysis/moteurrenard.h
  ss_analysis/moteurlapack.h
  td_simulation/tdengine.h
  td_simulation/tdresults.h
  td_simulation/tdresultsidentifier.h
  td_simulation/tdresultsbank.h
  td_simulation/simulator_sw.h
  td_simulation/scenarios/scenario.h
  td_simulation/scenarios/event.h
  td_simulation/scenarios/scenarioset.h
  emulator_hw/tdemulator.h
  emulator_hw/moteurfengtian.h
  emulator_hw/emulator.h
  emulator_hw/encoder.h
  emulator_hw/hardware_model/slice.h
  emulator_hw/hardware_model/sliceanalog.h
  emulator_hw/hardware_model/slicedigital.h
  emulator_hw/hardware_model/potentiometer.h
  emulator_hw/hardware_model/dac.h
  emulator_hw/hardware_model/node.h
  emulator_hw/hardware_model/emulatorbranch.h
  emulator_hw/hardware_model/emulatorhw.h
  emulator_hw/hardware_model/atom.h
  emulator_hw/hardware_model/gpfpqpipeline.h
  emulator_hw/hardware_model/gpfslackpipeline.h
  emulator_hw/hardware_model/tdgeneratorpipeline.h
  emulator_hw/hardware_model/tdconstzloadpipeline.h
  emulator_hw/hardware_model/tdconstploadpipeline.h
  emulator_hw/hardware_model/tdconstiloadpipeline.h
  emulator_hw/hardware_model/pipeline.h
  emulator_hw/powersystem_model/pwsmappermodel.h
  emulator_hw/powersystem_model/pwsmappermodelelement.h
  emulator_hw/usbfpgainterface.h
  gui/aboutdialog.h
  gui/crashreportsdialog.h
  gui/mainwindow.h
  gui/sidepane.h
  gui/auxiliary/guiauxiliary.h
  gui/auxiliary/qtcompat.h
  gui/auxiliary/qwtcompat.h
  gui/auxiliary/propertydialog.h
  gui/console/console.h
  gui/console/qdebugstream.h
  gui/powersystem_editor/powersystemeditor.h
  gui/powersystem_editor/schematicviewer.h
  gui/powersystem_editor/schematiceditor.h
  gui/powersystem_editor/tabularpowersysteminterface.h
  gui/powersystem_editor/tabularpowersystemview.h
  gui/powersystem_editor/tabularpowersystemeditor.h
  gui/powersystem_editor/powersystemeditordialogs.h
  gui/powersystem_editor/powersystem_model/pwsschematicmodel.h
  gui/powersystem_editor/powersystem_model/pwsschematicmodelelement.h
  gui/ssanalysis_editor/ssanalysiseditor.h
  gui/ssanalysis_editor/powerfloweditor.h
  gui/emulator_hw_editor/slicewidget.h
  gui/emulator_hw_editor/mapperslicewidget.h
  gui/emulator_hw_editor/mapperemulatoreditor.h
  gui/emulator_hw_editor/mappereditor.h
  gui/emulator_hw_editor/fitterslicewidget.h
  gui/emulator_hw_editor/fitterslicetab.h
  gui/emulator_hw_editor/fittereditor.h
  gui/emulator_hw_editor/fitteremulatoreditor.h
  gui/emulator_hw_editor/tabularmapperinterface.h
  gui/emulator_hw_editor/tabularmapperview.h
  gui/emulator_hw_editor/tabularmappereditor.h
  gui/emulator_hw_editor/nodedialog.h
  gui/emulator_hw_editor/emulatorbranchdialog.h
  gui/emulator_hw_editor/calibrationeditor.h
  gui/emulator_hw_editor/communicationeditor.h
  gui/emulator_hw_editor/auxiliaryeditor.h
  gui/emulator_hw_editor/rawwritetodevicedialog.h
  gui/emulator_hw_editor/rawreadfromdevicedialog.h
  gui/emulator_hw_editor/logencodingdialog.h
  gui/scenario_editor/scenarioeditor.h
  gui/scenario_editor/autogeneratescenariosdialog.h
  gui/tdanalysis_editor/tdanalysiseditor.h
  gui/tdanalysis_editor/resultsrequesteditor.h
  gui/tdanalysis_editor/resultsbankeditor.h
  gui/tdanalysis_editor/plotpropertiesdialog.h
  gui/tdanalysis_editor/deletecurvedialog.h
  gui/tdanalysis_editor/curvepropertiesdialog.h
  gui/tdanalysis_editor/tdanalysiseditordialogs.h
  gui/tdanalysis_editor/resultsrequestdialog.h
  gui/tdanalysis_editor/resultsrequestdetailsdialog.h
  gui/tdanalysis_editor/resultsvisualizationeditor.h
  gui/tdanalysis_editor/resultsdbbrowser.h
  gui/tdanalysis_editor/addplotdialog.h
)

# The application's version is project()'s; only this file is told it, so a
# new version does not rebuild everything
set_source_files_properties(auxiliary/versioninfo.cpp PROPERTIES
  COMPILE_DEFINITIONS "ELABTSAOT2_VERSION=\"${PROJECT_VERSION}\"")

#------------------ Core ------------------
# Everything but main.cpp, shared by the application and the tests. An
# object library, so that the compiled-in resources are kept.
add_library(elabtsaot2_core OBJECT
  ${ELABTSAOT2_SOURCES}
  ${ELABTSAOT2_HEADERS}
  resources/elab-tsaot2.qrc
)
target_include_directories(elabtsaot2_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  auxiliary
  powersystem
  powersystem/pwsmodel
  importer_exporter
  ss_analysis
  td_simulation
  emulator_hw
  emulator_hw/hardware_model
  emulator_hw/powersystem_model
  td_simulation/scenarios
  gui
  gui/auxiliary
  gui/powersystem_editor
  gui/powersystem_editor/powersystem_model
  gui/ssanalysis_editor
  gui/emulator_hw_editor
  gui/scenario_editor
  gui/tdanalysis_editor
  gui/console
)
target_link_libraries(elabtsaot2_core PUBLIC
  Qt${QT_VERSION_MAJOR}::Core
  Qt${QT_VERSION_MAJOR}::Gui
  Qt${QT_VERSION_MAJOR}::Widgets
  Qt${QT_VERSION_MAJOR}::Xml
  Qt${QT_VERSION_MAJOR}::Svg
  Qwt::Qwt
  Boost::headers
  LAPACK::LAPACK
  LibXml2::LibXml2
)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(elabtsaot2_core PUBLIC -Wall -Wextra
    $<$<BOOL:${ELABTSAOT2_WERROR}>:-Werror>)
elseif(MSVC)
  # /W3 is CMake's default for MSVC. /utf-8: some sources are UTF-8 (with
  # and without a BOM). /external:W0: no warnings from the headers of the
  # libraries (Qt, Qwt, Boost), which CMake passes as external includes.
  target_compile_options(elabtsaot2_core PUBLIC /utf-8 /external:W0
    $<$<BOOL:${ELABTSAOT2_WERROR}>:/WX>)
endif()
# ASan and UBSan for the core, the application and the tests. Undefined
# behaviour stops the program, so that a test that hits it fails.
if(ELABTSAOT2_SANITIZE)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" OR MINGW OR MSVC)
    message(FATAL_ERROR
      "ELABTSAOT2_SANITIZE needs GCC or Clang on Linux or macOS; "
      "MinGW's GCC has no sanitizer runtime.")
  endif()
  set(ELABTSAOT2_SANITIZE_FLAGS -fsanitize=address,undefined
    -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
  target_compile_options(elabtsaot2_core PUBLIC ${ELABTSAOT2_SANITIZE_FLAGS})
  target_link_options(elabtsaot2_core PUBLIC ${ELABTSAOT2_SANITIZE_FLAGS})
endif()
# The fuzzers need the core to record which code an input reaches
if(ELABTSAOT2_FUZZ)
  if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "ELABTSAOT2_FUZZ needs Clang on Linux.")
  endif()
  if(NOT ELABTSAOT2_SANITIZE)
    message(FATAL_ERROR "ELABTSAOT2_FUZZ needs ELABTSAOT2_SANITIZE=ON.")
  endif()
  target_compile_options(elabtsaot2_core PUBLIC -fsanitize=fuzzer-no-link)
  target_link_options(elabtsaot2_core PUBLIC -fsanitize=fuzzer-no-link)
endif()
# Clang warns about Boost uBLAS's use of the deprecated std::iterator; this
# header turns that warning off for uBLAS only (see the header)
target_compile_options(elabtsaot2_core PUBLIC
  "$<$<CXX_COMPILER_ID:Clang,AppleClang>:SHELL:-include \"${CMAKE_CURRENT_SOURCE_DIR}/auxiliary/ublascompat.h\">")
target_compile_definitions(elabtsaot2_core PUBLIC
  $<$<NOT:$<CONFIG:Debug>>:BOOST_UBLAS_NDEBUG BOOST_UBLAS_CHECK_FALSE>
)

# CyUSB: the link to the emulator hardware. CYUSB_PATH/lib must hold a
# CyUSB.lib built from cyusb/ for the same architecture (see README); by
# default that is cyusb/lib/. Without ELABTSAOT2_CYUSB, the hardware calls
# report that no USB support was built in.
if(ELABTSAOT2_CYUSB)
  if(NOT WIN32)
    message(FATAL_ERROR "ELABTSAOT2_CYUSB is only supported on Windows.")
  endif()
  find_library(CYUSB_LIBRARY_RELEASE CyUSB
    PATHS "${CYUSB_PATH}/lib" NO_DEFAULT_PATH)
  if(NOT CYUSB_LIBRARY_RELEASE)
    message(FATAL_ERROR "ELABTSAOT2_CYUSB: no CyUSB.lib in ${CYUSB_PATH}/lib. "
      "Build CyUSB.dll from cyusb/ with MSVC, for the same architecture, and "
      "copy CyUSB.dll and CyUSB.lib there, or set CYUSB_PATH (see README.md).")
  endif()
  find_library(CYUSB_LIBRARY_DEBUG CyUSBd
    PATHS "${CYUSB_PATH}/lib" NO_DEFAULT_PATH)
  if(NOT CYUSB_LIBRARY_DEBUG)
    set(CYUSB_LIBRARY_DEBUG "${CYUSB_LIBRARY_RELEASE}")
  endif()
  target_compile_definitions(elabtsaot2_core PUBLIC ELABTSAOT2_CYUSB)
  target_include_directories(elabtsaot2_core PUBLIC "${CYUSB_PATH}/include")
  target_link_libraries(elabtsaot2_core PUBLIC
    $<$<CONFIG:Debug>:${CYUSB_LIBRARY_DEBUG}>
    $<$<NOT:$<CONFIG:Debug>>:${CYUSB_LIBRARY_RELEASE}>
  )
endif()

# The Sentry SDK, for crash reports (scripts/build-sentry-sdk.sh builds it).
# Only crashreporter.cpp uses it, so only that file gets its settings.
if(ELABTSAOT2_SENTRY)
  if(NOT WIN32 OR (MINGW AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang"))
    message(FATAL_ERROR "ELABTSAOT2_SENTRY needs Windows, and Clang (MSYS2 "
      "CLANG64) or MSVC: the Sentry SDK does not support MinGW's GCC.")
  endif()
  find_package(sentry REQUIRED CONFIG)
  set_source_files_properties(auxiliary/crashreporter.cpp PROPERTIES
    COMPILE_DEFINITIONS
      "ELABTSAOT2_SENTRY;ELABTSAOT2_SENTRY_DSN=\"${ELABTSAOT2_SENTRY_DSN}\";$<TARGET_PROPERTY:sentry::sentry,INTERFACE_COMPILE_DEFINITIONS>"
    INCLUDE_DIRECTORIES
      "$<TARGET_PROPERTY:sentry::sentry,INTERFACE_INCLUDE_DIRECTORIES>")
  target_link_libraries(elabtsaot2_core INTERFACE sentry::sentry)
endif()

# Lets a MinGW build link against the MSVC-built, __stdcall CyUSB.dll
if(MINGW)
  target_link_options(elabtsaot2_core PUBLIC
    -Wl,--enable-stdcall-fixup
    -Wl,--enable-auto-import
    -Wl,--enable-runtime-pseudo-reloc
  )
endif()

#------------------ Application ------------------
set(ELABTSAOT2_TARGET elab-tsaot2)
add_executable(${ELABTSAOT2_TARGET} WIN32 main.cpp)
if(WIN32)
  # Application icon
  target_sources(${ELABTSAOT2_TARGET} PRIVATE resources/elab-tsaot2.rc)
endif()
target_link_libraries(${ELABTSAOT2_TARGET} PRIVATE elabtsaot2_core)
if(ELABTSAOT2_SENTRY)
  # The SDK and its crash handler run from the application's folder
  add_custom_command(TARGET ${ELABTSAOT2_TARGET} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      $<TARGET_FILE:sentry::sentry>
      $<TARGET_FILE:sentry_crashpad::crashpad_handler>
      $<TARGET_FILE:sentry_crashpad::crashpad_wer>
      $<TARGET_FILE_DIR:${ELABTSAOT2_TARGET}>)
endif()

#------------------ Tests ------------------
if(BUILD_TESTING)
  enable_testing()
  find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)
  # One test program per area of the core, each with the helpers they share
  set(ELABTSAOT2_TEST_AREAS
    auxiliary emulator examples gui io powerflow scenario simulator)
  if(ELABTSAOT2_SENTRY)
    list(APPEND ELABTSAOT2_TEST_AREAS crashreporter)
  endif()
  foreach(area ${ELABTSAOT2_TEST_AREAS})
    add_executable(tst_${area} tests/tst_${area}.cpp tests/testsupport.cpp)
    target_link_libraries(tst_${area} PRIVATE
      elabtsaot2_core Qt${QT_VERSION_MAJOR}::Test)
    target_include_directories(tst_${area} PRIVATE tests)
    # The tests load the example projects in examples/ and the reference
    # cases in tests/data/
    target_compile_definitions(tst_${area} PRIVATE
      ELABTSAOT2_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples"
      ELABTSAOT2_TESTDATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
    add_test(NAME tst_${area} COMMAND tst_${area})
  endforeach()
  # Widgets without a display; the suppressions hide leaks in Qt's offscreen
  # platform plugin when the tests are built with the sanitizers
  set_tests_properties(tst_gui PROPERTIES ENVIRONMENT
    "QT_QPA_PLATFORM=offscreen;LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/tests/lsan.supp")
endif()

#------------------ Fuzzers ------------------
if(ELABTSAOT2_FUZZ)
  # One program per file format; see CONTRIBUTING.md
  foreach(format powersystem)
    add_executable(fuzz_${format} fuzz/fuzz_${format}.cpp fuzz/xmlmutator.cpp)
    target_link_libraries(fuzz_${format} PRIVATE elabtsaot2_core)
    target_link_options(fuzz_${format} PRIVATE -fsanitize=fuzzer)
  endforeach()
endif()
