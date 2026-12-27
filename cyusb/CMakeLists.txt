cmake_minimum_required(VERSION 3.15)

# CMP0091 (3.15+) lets CMAKE_MSVC_RUNTIME_LIBRARY pick the CRT.
project(cyusb VERSION 1.1.0 LANGUAGES CXX)

if(NOT MSVC)
  message(FATAL_ERROR
    "cyusb links the prebuilt Cypress CyAPI.lib, which needs the MSVC toolchain on Windows.")
endif()

option(CYUSB_BUILD_TEST "Build the interactive hardware test (cyusb_test)" ON)
option(CYUSB_WARNINGS_AS_ERRORS "Treat compiler warnings as errors (/WX)" OFF)

# CyAPI.lib was built against the static CRT (LIBCMT), so match it.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

# Keep the DLL next to the test executable so it runs from the build tree.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
  set(CYAPI_ARCH x64)
else()
  set(CYAPI_ARCH x86)
endif()

# Cypress's CyAPI lives with the other third-party code
set(CYAPI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/cypress-cyapi)

add_library(CyAPI STATIC IMPORTED)
set_target_properties(CyAPI PROPERTIES
  IMPORTED_LOCATION ${CYAPI_DIR}/lib/${CYAPI_ARCH}/CyAPI.lib
  INTERFACE_INCLUDE_DIRECTORIES ${CYAPI_DIR}/include
)
# CyAPI uses SetupAPI and device notifications. It was built with an older
# MSVC, so VS2015+ needs legacy_stdio_definitions for its sprintf calls.
set(CYAPI_DEPS setupapi user32)
if(MSVC_VERSION GREATER_EQUAL 1900)
  list(APPEND CYAPI_DEPS legacy_stdio_definitions)
endif()
set_property(TARGET CyAPI PROPERTY INTERFACE_LINK_LIBRARIES ${CYAPI_DEPS})

add_library(CyUSB SHARED
  src/cyusb.cpp
  src/cyusb_imp.cpp
  src/cyusb_imp.h
  include/cyusb.h
)
target_include_directories(CyUSB
  PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)
# CyUSBVersion() returns the project() version above
target_compile_definitions(CyUSB PRIVATE _CRT_SECURE_NO_WARNINGS
  CYUSB_VERSION="${PROJECT_VERSION}")
target_link_libraries(CyUSB PRIVATE CyAPI)
# CyUSB.dll, and CyUSBd.dll for Debug, the names elabtsaot2 links
set_target_properties(CyUSB PROPERTIES DEBUG_POSTFIX d)

if(CYUSB_BUILD_TEST)
  add_executable(cyusb_test test/main.cpp)
  target_link_libraries(cyusb_test PRIVATE CyUSB)
endif()

# Warning level for our own code. The CyAPI headers come in through an
# imported target, so CMake treats them as system headers and keeps their
# warnings out.
foreach(target CyUSB cyusb_test)
  if(TARGET ${target})
    target_compile_options(${target} PRIVATE /W4
      $<$<BOOL:${CYUSB_WARNINGS_AS_ERRORS}>:/WX>)
  endif()
endforeach()
