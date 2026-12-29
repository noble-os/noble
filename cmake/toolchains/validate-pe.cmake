# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

# For `auxid validate`, which can pass only fixed arguments: takes the architecture from the environment.
# try_compile() and every later run of CMake read this file again, so the first choice is kept in the cache.
if(DEFINED ENV{NOBLEOS_ARCH})
  set(_nobleos_arch "$ENV{NOBLEOS_ARCH}")
else()
  set(_nobleos_arch "amd64")
endif()
set(NOBLEOS_ARCH "${_nobleos_arch}" CACHE STRING "Target architecture (amd64 or arm64)")

include(${CMAKE_CURRENT_LIST_DIR}/${NOBLEOS_ARCH}-pe.cmake)
