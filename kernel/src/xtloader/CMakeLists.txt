# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

add_executable(nos-xtloader)
set_target_properties(nos-xtloader PROPERTIES
  OUTPUT_NAME "xtloader"
  SUFFIX ""
)

target_sources(nos-xtloader
  PRIVATE
    cpp/main.cpp
    cpp/address-space.cpp
    cpp/memory-manager.cpp
    cpp/platform.cpp
    cpp/range-list.cpp
    cpp/screen.cpp
    cpp/xtloader.cpp
)

target_include_directories(nos-xtloader
  PRIVATE
    hpp
)

target_link_libraries(nos-xtloader
  PRIVATE
    nos::base
    nos::acpi
    nos::hal
    Auxid::libauxid-core
)

target_link_options(nos-xtloader PRIVATE
  LINKER:/entry:xt_loader_main
  LINKER:/subsystem:native
  LINKER:/base:0xffffffff80000000
  LINKER:/dynamicbase
  LINKER:/align:4096
  LINKER:/debug:dwarf
  LINKER:/brepro
  LINKER:/nodefaultlib
  LINKER:/opt:noref
)

install(TARGETS nos-xtloader
  RUNTIME DESTINATION .
)
