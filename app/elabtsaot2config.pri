
#------------------ Paths and additional configs ------------------
# Machine-specific settings can go in elabtsaot2local.pri (not in git), for
# example QWT_PATH, BOOST_PATH, LAPACK_PATH, LIBXML2_PATH or BOOST_LIB_SUFFIX.
# Without it, the libraries are looked up in the compiler's default locations
# (libxml2 through pkg-config).
exists( $$PWD/elabtsaot2local.pri ) {
  include( $$PWD/elabtsaot2local.pri )
}
isEmpty( ELABTSAOT2_ROOT ) {
  ELABTSAOT2_ROOT = $$PWD
}
isEmpty( BUILD_DIR ) {
  BUILD_DIR = $$OUT_PWD
}

#------------------ General ------------------
lessThan( QT_MAJOR_VERSION, 5 ) | greaterThan( QT_MAJOR_VERSION, 5 ) {
  # Not yet ported to Qt 6: the code still uses QRegExp, qrand and
  # QVector::fromStdVector, which Qt 6 removed, and has not been built
  # against Qt 6
  error( "elab-tsaot2 needs Qt 5." )
}
CONFIG += qt c++17
QT += core gui widgets xml

#------------------ Build ------------------
# Lets a MinGW build link against the MSVC-built, __stdcall CyUSB.dll
win32-g++ {
  QMAKE_LFLAGS *= -Wl,-enable-stdcall-fixup \
                  -Wl,-enable-auto-import \
                  -Wl,-enable-runtime-pseudo-reloc
}

#------------------ Target ------------------
BUILD_SUFFIX =
TARGET = elab-tsaot2
nospies{
  message("Building a version with no SPY support ... ")
  NOSPIES_DIR_SUFFIX = _nospies

  BUILD_SUFFIX = $${BUILD_SUFFIX}$${NOSPIES_DIR_SUFFIX}
}
TARGET = $${TARGET}$${BUILD_SUFFIX}
TEMPLATE = app

CONFIG( debug, debug|release ) {
  DEBUGORRELEASE = debug
} else {
  DEBUGORRELEASE = release
}
OBJECTS_DIR = $${BUILD_DIR}/$${DEBUGORRELEASE}/.obj$${BUILD_SUFFIX}
MOC_DIR = $${BUILD_DIR}/$${DEBUGORRELEASE}/.moc$${BUILD_SUFFIX}
RCC_DIR = $${BUILD_DIR}/$${DEBUGORRELEASE}/.rcc$${BUILD_SUFFIX}
UI_DIR = $${BUILD_DIR}/$${DEBUGORRELEASE}/.ui$${BUILD_SUFFIX}
