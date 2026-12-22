# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

add_executable(nos-xt)
set_target_properties(nos-xt PROPERTIES
  OUTPUT_NAME "xtkern"
  SUFFIX ""
)

target_sources(nos-xt
  PRIVATE
    cpp/main.cpp
)

target_include_directories(nos-xt
  PRIVATE
    hpp
)

target_link_libraries(nos-xt
  PRIVATE
    nos::base
)

target_link_options(nos-xt PRIVATE
  LINKER:/entry:xt_kernel_main
  LINKER:/subsystem:native
  LINKER:/base:0xffffffff80000000
  LINKER:/dynamicbase
  LINKER:/align:4096
  LINKER:/debug:dwarf
  LINKER:/brepro
  LINKER:/nodefaultlib
  LINKER:/opt:noref
)

install(TARGETS nos-xt
  RUNTIME DESTINATION .
)
