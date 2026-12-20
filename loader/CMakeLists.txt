# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

cmake_minimum_required(VERSION 3.28)

project(nos_loader VERSION 0.0.1 LANGUAGES C CXX)

if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang" OR NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "NobleOS only support compilation with clang.")
endif()

set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)

find_package(nos-base REQUIRED)
find_package(nos-hal REQUIRED)

add_subdirectory(src/)
