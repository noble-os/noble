# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

include(${CMAKE_CURRENT_LIST_DIR}/llvm.cmake)

set(NOBLE_WINDOWS_TRIPLE x86_64-unknown-windows)
set(CMAKE_C_COMPILER_TARGET   ${NOBLE_WINDOWS_TRIPLE})
set(CMAKE_CXX_COMPILER_TARGET ${NOBLE_WINDOWS_TRIPLE})

set(CMAKE_C_COMPILE_OPTIONS_TARGET   "--target=")
set(CMAKE_CXX_COMPILE_OPTIONS_TARGET "--target=")
foreach(lang C CXX)
  set(CMAKE_${lang}_LINKER_WRAPPER_FLAG "-Wl,")
  set(CMAKE_${lang}_LINKER_WRAPPER_FLAG_SEP ",")
  set(CMAKE_${lang}_DEPFILE_FORMAT gcc)
  set(CMAKE_${lang}_DEPENDS_USE_COMPILER TRUE)
  set(CMAKE_DEPFILE_FLAGS_${lang} "-MD -MT <DEP_TARGET> -MF <DEP_FILE>")
  set(CMAKE_${lang}_FLAGS_DEBUG_INIT          "-O0")
  set(CMAKE_${lang}_FLAGS_RELEASE_INIT        "-O2 -DNDEBUG")
  set(CMAKE_${lang}_FLAGS_RELWITHDEBINFO_INIT "-O2 -DNDEBUG")
  set(CMAKE_${lang}_FLAGS_MINSIZEREL_INIT     "-Os -DNDEBUG")
endforeach()

cmake_path(GET NOBLE_CLANGXX PARENT_PATH _noble_llvm_bin)
set(NOBLE_C_INCLUDES
  "-nostdlibinc -isystem ${CMAKE_CURRENT_LIST_DIR}/../../base/src/libcxx/inc/libcxx/c")
set(NOBLE_FREESTANDING_INCLUDES
  "-nostdinc++ -isystem ${CMAKE_CURRENT_LIST_DIR}/../../base/src/libcxx/inc/libcxx -isystem ${_noble_llvm_bin}/../include/c++/v1 ${NOBLE_C_INCLUDES}")

# A wrong index or an empty optional stops with a trap instruction. Strict C++ relies on it.
set(NOBLE_CXX_CHECKS "-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST")
set(NOBLE_SEH_FLAGS "-fasync-exceptions")
set(NOBLE_ABI_FLAGS "-ffreestanding -fshort-wchar -mno-red-zone -mno-stack-arg-probe -fno-stack-protector -funwind-tables -fms-extensions -gdwarf")
set(CMAKE_C_FLAGS_INIT   "${NOBLE_ABI_FLAGS} ${NOBLE_C_INCLUDES}")
set(CMAKE_CXX_FLAGS_INIT "${NOBLE_ABI_FLAGS} ${NOBLE_FREESTANDING_INCLUDES} ${NOBLE_CXX_CHECKS} -fno-exceptions -fno-rtti")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=lld-link -nostdlib -Wl,-ignore:longsections")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
