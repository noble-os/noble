# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
  set(HAL_ARCH amd64)
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
  set(HAL_ARCH arm64)
else()
  message(FATAL_ERROR "HAL supports only amd64 and arm64, not ${CMAKE_SYSTEM_PROCESSOR}")
endif()

add_library(nos-hal STATIC)
add_library(nos::hal ALIAS nos-hal)
set_target_properties(nos-hal PROPERTIES EXPORT_NAME hal)

target_sources(nos-hal
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS inc
)

target_link_libraries(nos-hal
  PRIVATE
    nos::base
)

add_subdirectory(imp/${HAL_ARCH}/)

install(TARGETS nos-hal
  EXPORT nos-hal-targets
  ARCHIVE  DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT nos-hal-targets
  NAMESPACE   nos::
  FILE        nos-hal-targets.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-hal
)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/nos-hal-config.cmake" [=[
include(CMakeFindDependencyMacro)
find_dependency(nos-base)
include("${CMAKE_CURRENT_LIST_DIR}/nos-hal-targets.cmake")
]=])
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/nos-hal-config.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-hal
)
