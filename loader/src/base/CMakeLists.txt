# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

add_library(nos-loader-base OBJECT)
add_library(nos::loader::base ALIAS nos-loader-base)

target_sources(nos-loader-base
  PRIVATE
    imp/cpp/loader-base.cpp
    imp/cpp/platform.cpp
    imp/cpp/fs.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS inc
    FILES
      inc/loader-base/fs.hpp
      inc/loader-base/l2-handoff.hpp
      inc/loader-base/loader-base.hpp
)

target_include_directories(nos-loader-base
  PRIVATE
    imp/hpp
)

target_link_libraries(nos-loader-base
  PUBLIC
    Auxid::libauxid-core
    nos::base
    nos::loader::efi
)
