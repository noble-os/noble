// SPDX-License-Identifier: GPL-3.0-or-later
// NobleOS
// Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <efi/types.hpp>
#include <efi/protocol/device_path.hpp>
#include <efi/protocol/file.hpp>
#include <efi/protocol/graphics_output.hpp>
#include <efi/protocol/loaded_image.hpp>
#include <efi/protocol/rng.hpp>
#include <efi/protocol/serial_io.hpp>
#include <efi/protocol/simple_text.hpp>
#include <efi/system_table.hpp>

namespace nos::loader::efi
{
  // Only trusted code may use these. Everything else calls the firmware through functions that check what comes back.

  // SAFETY: only initialize() sets it, and the loader runs on one processor.
  AU_UNSAFE extern Handle g_ih;
  // SAFETY: only initialize() sets it, and the loader runs on one processor.
  AU_UNSAFE extern SystemTable *g_st;
  // SAFETY: only initialize() and exit_boot_services() set it, and the loader runs on one processor.
  AU_UNSAFE extern BootServices *g_bs;
  // SAFETY: only initialize() sets it, and the loader runs on one processor.
  AU_UNSAFE extern RuntimeServices *g_rs;

  AU_NEEDS_TRUSTED("both come from the firmware, which called the entry point with them")
  auto initialize(Handle ih, SystemTable *st) -> void;

  // The address of a table that the firmware has for the system, such as the ACPI tables. 0 if there is none.
  [[nodiscard]] auto find_configuration_table(const Guid &guid) -> u64;
} // namespace nos::loader::efi
