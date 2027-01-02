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

add_executable(nos-loader)
set_target_properties(nos-loader PROPERTIES
  OUTPUT_NAME "${LOADER_EFI_NAME}"
  SUFFIX ".EFI"
)

# The code for the ACPI tables belongs to the kernel project. It needs nothing else of it.
cmake_path(SET ACPI_DIR NORMALIZE "${CMAKE_CURRENT_SOURCE_DIR}/../../../kernel/src/acpi")

target_sources(nos-loader
  PRIVATE
    ${ACPI_DIR}/imp/cpp/acpi.cpp
    cpp/main.cpp
    cpp/acpi-check.cpp
    cpp/cpu-check.cpp
    cpp/fs.cpp
    cpp/memory-regions.cpp
    cpp/platform.cpp
)

target_include_directories(nos-loader
  PRIVATE
    hpp
    ${ACPI_DIR}/inc
)

target_compile_definitions(nos-loader
  PRIVATE
    LOADER_ARCH_ARM64=${LOADER_ARCH_ARM64}
    LOADER_ARCH_AMD64=${LOADER_ARCH_AMD64}
)

target_link_libraries(nos-loader
  PRIVATE
    Auxid::libauxid-core
    nos::base
    nos::loader::efi
)

target_link_options(nos-loader PRIVATE
  LINKER:/entry:efi_main
  LINKER:/subsystem:efi_application
)

install(TARGETS nos-loader
  RUNTIME DESTINATION .
)
