# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

add_executable(nos-kernel)
set_target_properties(nos-kernel PROPERTIES
  OUTPUT_NAME "kernel"
  SUFFIX ""
)

target_sources(nos-kernel
  PRIVATE
    cpp/kernel.cpp
)

target_include_directories(nos-kernel
  PRIVATE
    hpp
)

target_link_libraries(nos-kernel
  PRIVATE
    Auxid::libauxid-core
    nos::base
)

target_link_options(nos-kernel PRIVATE
  LINKER:/entry:nos_kernel_main
  LINKER:/subsystem:native
  LINKER:/base:0xffffffff80000000
  LINKER:/dynamicbase
  LINKER:/align:4096
  LINKER:/debug:dwarf
  LINKER:/brepro
  LINKER:/nodefaultlib
  LINKER:/opt:noref
)

install(TARGETS nos-kernel
  EXPORT nos-kernel-targets
  DESTINATION ${INSTALL_DIR}
)
