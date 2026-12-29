# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

cmake_minimum_required(VERSION 3.28)

project(NobleOS VERSION 0.0.1 LANGUAGES NONE)

set(NOBLEOS_ARCH "amd64" CACHE STRING "Target architecture (amd64 or arm64)")
if(NOT NOBLEOS_ARCH MATCHES "^(amd64|arm64)$")
  message(FATAL_ERROR "NOBLEOS_ARCH must be amd64 or arm64, not ${NOBLEOS_ARCH}")
endif()

# `auxid validate` reads one build directory, so there every project is a part of this one. Nothing in it is shipped.
if(AUXID_VALIDATING)
  enable_language(C CXX)
  foreach(package nos-base nos-hal)
    # The targets of the package are in this build already, so find_package() has nothing to load.
    file(WRITE "${CMAKE_FIND_PACKAGE_REDIRECTS_DIR}/${package}-config.cmake" "")
  endforeach()
  foreach(project base hal loader kernel os)
    add_subdirectory(${project})
  endforeach()
  add_library(Auxid::libauxid-core ALIAS libauxid-core) # Its name in the installed package.
  return()
endif()

include(ExternalProject)

set(NOBLEOS_ROOT "${CMAKE_CURRENT_LIST_DIR}")
set(NOBLEOS_STAGING "${CMAKE_BINARY_DIR}/staging")
set(NOBLEOS_DIST "${CMAKE_BINARY_DIR}/dist")
set(NOBLEOS_TOOLCHAINS "${NOBLEOS_ROOT}/cmake/toolchains")

function(nobleos_add_project name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "INSTALL_DIR" "DEPENDS")
  ExternalProject_Add(
    nos_${name}
    DEPENDS      ${arg_DEPENDS}
    SOURCE_DIR   ${NOBLEOS_ROOT}/${name}
    BINARY_DIR   ${CMAKE_BINARY_DIR}/${name}
    INSTALL_DIR  ${arg_INSTALL_DIR}
    BUILD_ALWAYS TRUE
    CMAKE_ARGS
      -DCMAKE_TOOLCHAIN_FILE=${NOBLEOS_TOOLCHAINS}/${NOBLEOS_ARCH}-pe.cmake
      -DCMAKE_PREFIX_PATH=${NOBLEOS_STAGING}
      -DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>
      -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
  )
endfunction()

nobleos_add_project(base   INSTALL_DIR ${NOBLEOS_STAGING})
nobleos_add_project(hal    INSTALL_DIR ${NOBLEOS_STAGING} DEPENDS nos_base)
nobleos_add_project(loader INSTALL_DIR ${NOBLEOS_DIST}    DEPENDS nos_base nos_hal)
nobleos_add_project(kernel INSTALL_DIR ${NOBLEOS_DIST}    DEPENDS nos_base nos_hal)
nobleos_add_project(os     INSTALL_DIR ${NOBLEOS_DIST}    DEPENDS nos_base nos_hal nos_loader nos_kernel)
