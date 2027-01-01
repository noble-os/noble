# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

add_library(nos-loader-efi STATIC)
add_library(nos::loader::efi ALIAS nos-loader-efi)

target_sources(nos-loader-efi
  PRIVATE
    imp/cpp/efi.cpp
    imp/cpp/memory_map.cpp
    imp/cpp/protocol/device_path.cpp
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS inc
)

target_link_libraries(nos-loader-efi
  PUBLIC
    Auxid::libauxid-core
)
