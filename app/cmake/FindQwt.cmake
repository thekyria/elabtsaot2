# Finds Qwt, which ships no CMake package of its own.
#
# Looks in QWT_PATH first (a Qwt installed from source: include/ and lib/),
# then in the usual places, for the layouts of:
# - Debian/Ubuntu: include/qwt/, lib/libqwt-qt5.so
# - MSYS2 Qt 5: include/qt5/qwt-qt5/, lib/libqwt-qt5.dll.a
# - MSYS2 Qt 6: include/qwt-qt6/, lib/libqwt-qt6.dll.a
# QT_VERSION_MAJOR must be set (5 or 6) before find_package(Qwt).
#
# Defines Qwt_FOUND, Qwt_VERSION and the imported target Qwt::Qwt.

set(_qwt_qt "qt${QT_VERSION_MAJOR}")

find_path(Qwt_INCLUDE_DIR qwt.h
  HINTS "${QWT_PATH}/include"
  PATH_SUFFIXES "qwt-${_qwt_qt}" "${_qwt_qt}/qwt-${_qwt_qt}" "${_qwt_qt}/qwt" qwt
)
find_library(Qwt_LIBRARY_RELEASE
  NAMES "qwt-${_qwt_qt}" qwt
  HINTS "${QWT_PATH}/lib"
)
find_library(Qwt_LIBRARY_DEBUG
  NAMES "qwt-${_qwt_qt}d" qwtd
  HINTS "${QWT_PATH}/lib"
)
if(Qwt_INCLUDE_DIR AND EXISTS "${Qwt_INCLUDE_DIR}/qwt_global.h")
  file(STRINGS "${Qwt_INCLUDE_DIR}/qwt_global.h" _qwt_version_line
    REGEX "^#define[ \t]+QWT_VERSION_STR[ \t]+\"[0-9.]+\"")
  string(REGEX REPLACE ".*\"([0-9.]+)\".*" "\\1" Qwt_VERSION "${_qwt_version_line}")
endif()
include(SelectLibraryConfigurations)
select_library_configurations(Qwt)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Qwt
  REQUIRED_VARS Qwt_LIBRARY Qwt_INCLUDE_DIR
  VERSION_VAR Qwt_VERSION
)

if(Qwt_FOUND AND NOT TARGET Qwt::Qwt)
  add_library(Qwt::Qwt UNKNOWN IMPORTED)
  set_target_properties(Qwt::Qwt PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${Qwt_INCLUDE_DIR}"
    # Qwt is a shared library; on Windows its headers need this to import
    # its symbols
    INTERFACE_COMPILE_DEFINITIONS QWT_DLL
  )
  if(Qwt_LIBRARY_RELEASE)
    set_property(TARGET Qwt::Qwt APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
    set_target_properties(Qwt::Qwt PROPERTIES
      IMPORTED_LOCATION_RELEASE "${Qwt_LIBRARY_RELEASE}")
  endif()
  if(Qwt_LIBRARY_DEBUG)
    set_property(TARGET Qwt::Qwt APPEND PROPERTY IMPORTED_CONFIGURATIONS DEBUG)
    set_target_properties(Qwt::Qwt PROPERTIES
      IMPORTED_LOCATION_DEBUG "${Qwt_LIBRARY_DEBUG}")
  endif()
  if(NOT Qwt_LIBRARY_RELEASE)
    set_target_properties(Qwt::Qwt PROPERTIES
      IMPORTED_LOCATION "${Qwt_LIBRARY_DEBUG}")
  else()
    set_target_properties(Qwt::Qwt PROPERTIES
      IMPORTED_LOCATION "${Qwt_LIBRARY_RELEASE}")
  endif()
endif()

mark_as_advanced(Qwt_INCLUDE_DIR Qwt_LIBRARY_RELEASE Qwt_LIBRARY_DEBUG)
