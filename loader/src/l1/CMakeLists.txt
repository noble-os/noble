# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
  set(LOADER_ARCH amd64)
  set(LOADER_EFI_NAME "BOOTX64")
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
  set(LOADER_ARCH arm64)
  set(LOADER_EFI_NAME "BOOTAA64")
else()
  message(FATAL_ERROR "Loader supports amd64 and arm64, not ${CMAKE_SYSTEM_PROCESSOR}")
endif()

add_executable(nos-loader-l1)
set_target_properties(nos-loader-l1 PROPERTIES
  OUTPUT_NAME "${LOADER_EFI_NAME}"
  SUFFIX ".EFI"
)

target_sources(nos-loader-l1
  PRIVATE
    cpp/main.cpp
)

target_include_directories(nos-loader-l1
  PRIVATE
    hpp
)

target_link_libraries(nos-loader-l1
  PRIVATE
    Auxid::libauxid-core
    nos::base
    nos::loader::efi
    nos::loader::base
)

target_link_options(nos-loader-l1 PRIVATE
  LINKER:-entry:efi_main
  LINKER:-subsystem:efi_application
)

install(TARGETS nos-loader-l1
  EXPORT nos-loader-l1-targets
  DESTINATION ${INSTALL_DIR}
)
