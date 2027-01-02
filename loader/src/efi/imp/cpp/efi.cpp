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

#include <efi/efi.hpp>

#include <auxid/macros.hpp>

namespace nos::loader::efi
{
  // SAFETY: only initialize() sets it, and the loader runs on one processor.
  AU_UNSAFE Handle g_ih{};
  // SAFETY: only initialize() sets it, and the loader runs on one processor.
  AU_UNSAFE SystemTable *g_st{};
  // SAFETY: only initialize() and exit_boot_services() set it, and the loader runs on one processor.
  AU_UNSAFE BootServices *g_bs{};
  // SAFETY: only initialize() sets it, and the loader runs on one processor.
  AU_UNSAFE RuntimeServices *g_rs{};

  auto initialize(Handle ih, SystemTable *st) -> void
  {
    // SAFETY: the caller promises that st is the system table, whose services are there from the start.
    AU_UNSAFE
    {
      g_ih = ih;
      g_st = st;
      g_bs = st->boot_services;
      g_rs = st->runtime_services;
    }
  }

  auto find_configuration_table(const Guid &guid) -> u64
  {
    // SAFETY: the system table is there from the start, and the firmware says how many entries there are.
    AU_UNSAFE
    {
      for (Size i = 0; i < g_st->number_of_table_entries; ++i)
      {
        const ConfigurationTable &table = g_st->configuration_table[i];
        if (table.vendor_guid.value == guid.value)
          return reinterpret_cast<u64>(table.vendor_table);
      }
    }
    return 0;
  }
} // namespace nos::loader::efi
