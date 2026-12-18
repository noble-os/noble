# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

include(GNUInstallDirs)

add_library(nos-os STATIC)
add_library(nos::os ALIAS nos-os)
set_target_properties(nos-os PROPERTIES EXPORT_NAME os)

target_sources(nos-os
  PRIVATE
    cpp/os.cpp
)

target_include_directories(nos-os
  PRIVATE
    hpp
)

target_link_libraries(nos-os
  PRIVATE
    libauxid-core
    nos::base
)

install(TARGETS nos-os
  EXPORT nos-os-targets
  ARCHIVE  DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(EXPORT nos-os-targets
  NAMESPACE   nos::
  FILE        nos-os-targets.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-os
)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/nos-os-config.cmake" [=[
include(CMakeFindDependencyMacro)
find_dependency(Auxid)
include("${CMAKE_CURRENT_LIST_DIR}/nos-os-targets.cmake")
]=])
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/nos-os-config.cmake"
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/nos-os
)
