# Tests for the application's core. They link every source file except
# main.cpp, the same as the application, so they build with the same
# dependencies. Run them with "make check".

include(../elabtsaot2config.pri)
include(../elab-tsaot2.pri)

TARGET = tst_core
QT += testlib
CONFIG += testcase console
CONFIG -= app_bundle

SOURCES += tst_core.cpp
