# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

add_library(nos-base STATIC)
add_library(nos::base ALIAS nos-base)
set_target_properties(nos-base PROPERTIES EXPORT_NAME base)

target_sources(nos-base
  PRIVATE
    imp/cpp/base.cpp
    imp/cpp/platform.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS inc
    FILES
      inc/base/base.hpp
      inc/base/acpi.hpp
      inc/base/platform.hpp
      inc/base/print.hpp
      inc/base/pe.hpp
      inc/base/xtloader.hpp
      inc/base/framebuffer.hpp
)

target_link_libraries(nos-base
  PUBLIC
    nos::base::libcxx
    libauxid-core
)

install(TARGETS nos-base
  EXPORT nos-base-targets
  ARCHIVE  DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT nos-base-targets
  NAMESPACE   nos::
  FILE        nos-base-targets.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-base
)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/nos-base-config.cmake" [=[
include(CMakeFindDependencyMacro)
find_dependency(Auxid)
include("${CMAKE_CURRENT_LIST_DIR}/nos-base-targets.cmake")
]=])
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/nos-base-config.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-base
)
