# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

include(GNUInstallDirs)

add_library(nos-base-libcxx STATIC)
add_library(nos::base::libcxx ALIAS nos-base-libcxx)
set_target_properties(nos-base-libcxx PROPERTIES EXPORT_NAME base::libcxx)

target_sources(nos-base-libcxx
  PRIVATE
    imp/cpp/runtime.cpp
    imp/cpp/memory.cpp
    imp/cpp/sort.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS inc
)

target_link_libraries(nos-base-libcxx
  PUBLIC
    libauxid-core
)

install(TARGETS nos-base-libcxx
  EXPORT nos-base-targets
  ARCHIVE  DESTINATION ${CMAKE_INSTALL_LIBDIR}
  FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
