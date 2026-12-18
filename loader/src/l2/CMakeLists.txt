# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

add_executable(nos-loader-l2)
set_target_properties(nos-loader-l2 PROPERTIES
  OUTPUT_NAME "LOADER"
  SUFFIX ".EFI"
)

target_sources(nos-loader-l2
  PRIVATE
    cpp/main.cpp
)

target_include_directories(nos-loader-l2
  PRIVATE
    hpp
)

target_link_libraries(nos-loader-l2
  PRIVATE
    Auxid::libauxid-core
    nos::base
    nos::loader::efi
    nos::loader::base
)

target_link_options(nos-loader-l2 PRIVATE
  LINKER:-entry:efi_main
  LINKER:-subsystem:efi_application
)

install(TARGETS nos-loader-l2
  EXPORT nos-loader-l2-targets
  DESTINATION ${INSTALL_DIR}
)
