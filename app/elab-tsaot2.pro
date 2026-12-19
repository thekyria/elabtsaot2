
#------------------ General ------------------
include(elabtsaot2config.pri)


#------------------ Version ------------------
VER_MAJ = 2
VER_MIN = 1
VER_PAT = 0
VERSION = $${VER_MAJ}.$${VER_MIN}.$${VER_PAT}


#----------------- Resources -----------------
# Platform dependent application icon resource
win32:RC_FILE = \
  $$ELABTSAOT2_ROOT/resources/elab-tsaot2.rc

#----------------- Sources and libraries -----------------
include(elab-tsaot2.pri)

SOURCES += \
  $$ELABTSAOT2_ROOT/main.cpp
