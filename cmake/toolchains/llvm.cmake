# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

set(NOBLE_LLVM_MIN_VERSION 23)

find_program(NOBLE_CLANG   NAMES clang   HINTS /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin /usr/lib/llvm-23/bin REQUIRED)
find_program(NOBLE_CLANGXX NAMES clang++ HINTS /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin /usr/lib/llvm-23/bin REQUIRED)

execute_process(COMMAND "${NOBLE_CLANGXX}" -dumpversion
                OUTPUT_VARIABLE _NOBLE_clang_version OUTPUT_STRIP_TRAILING_WHITESPACE)
if(_NOBLE_clang_version VERSION_LESS NOBLE_LLVM_MIN_VERSION)
  message(FATAL_ERROR
    "NOBLEOS needs LLVM ${NOBLE_LLVM_MIN_VERSION} or newer; ${NOBLE_CLANGXX} is ${_NOBLE_clang_version}. "
    "Install it (Homebrew: `brew install llvm`; Debian/Ubuntu: apt.llvm.org's llvm.sh "
    "${NOBLE_LLVM_MIN_VERSION} all) or point NOBLE_CLANG/NOBLE_CLANGXX at it.")
endif()

set(CMAKE_C_COMPILER   "${NOBLE_CLANG}")
set(CMAKE_CXX_COMPILER "${NOBLE_CLANGXX}")
