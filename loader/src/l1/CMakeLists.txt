# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")

  set(LOADER_EFI_NAME "BOOTX64")
  set(LOADER_ARCH_ARM64 0)
  set(LOADER_ARCH_AMD64 1)

elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")

  set(LOADER_EFI_NAME "BOOTAA64")
  set(LOADER_ARCH_ARM64 1)
  set(LOADER_ARCH_AMD64 0)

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
    cpp/cpu-check.cpp
)

target_include_directories(nos-loader-l1
  PRIVATE
    hpp
)

target_compile_definitions(nos-loader-l1
  PRIVATE
    LOADER_ARCH_ARM64=${LOADER_ARCH_ARM64}
    LOADER_ARCH_AMD64=${LOADER_ARCH_AMD64}
)

target_link_libraries(nos-loader-l1
  PRIVATE
    Auxid::libauxid-core
    nos::base
    nos::loader::base
)

target_link_options(nos-loader-l1 PRIVATE
  LINKER:/entry:efi_main
  LINKER:/subsystem:efi_application
)

install(TARGETS nos-loader-l1
  RUNTIME DESTINATION .
)
