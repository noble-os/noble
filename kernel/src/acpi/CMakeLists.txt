# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

# Everything that knows ACPI: the tables of the firmware, and its code (AML), which uACPI runs.
# An object library: every program that uses it has to link it directly, and also nos::hal.

include(${CMAKE_CURRENT_SOURCE_DIR}/../../vendor/uacpi/uacpi.cmake)

add_library(nos-acpi OBJECT)
add_library(nos::acpi ALIAS nos-acpi)

target_sources(nos-acpi
  PRIVATE
    imp/cpp/acpi.cpp
    imp/cpp/aml.cpp
    imp/cpp/host.cpp
    ${UACPI_SOURCES}
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS inc
)

target_include_directories(nos-acpi
  PRIVATE
    imp/hpp
)
target_include_directories(nos-acpi SYSTEM
  PRIVATE
    ${UACPI_INCLUDES}
)

target_compile_definitions(nos-acpi
  PRIVATE
    UACPI_DEFAULT_LOG_LEVEL=UACPI_LOG_WARN
)

target_link_libraries(nos-acpi
  PUBLIC
    nos::base
    Auxid::libauxid-core
  PRIVATE
    nos::hal
)
