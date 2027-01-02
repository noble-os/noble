# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

# Everything that depends on the architecture. Only the kernel project uses it.
# An object library: every program that uses it has to link it directly.

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
  set(HAL_ARCH amd64)
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
  set(HAL_ARCH arm64)
else()
  message(FATAL_ERROR "HAL supports only amd64 and arm64, not ${CMAKE_SYSTEM_PROCESSOR}")
endif()

add_library(nos-hal OBJECT)
add_library(nos::hal ALIAS nos-hal)

target_sources(nos-hal
  PRIVATE
    imp/common/cpp/paging.cpp
    imp/common/cpp/trap.cpp
    imp/${HAL_ARCH}/cpp/cpu.cpp
    imp/${HAL_ARCH}/cpp/serial.cpp
    imp/${HAL_ARCH}/cpp/trap.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS inc
)

target_include_directories(nos-hal
  PRIVATE
    imp/common/hpp
    imp/${HAL_ARCH}/hpp
)

target_link_libraries(nos-hal
  PUBLIC
    nos::base
    Auxid::libauxid-core
)
