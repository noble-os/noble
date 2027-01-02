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

import auxid;

#include <xtloader.hpp>

#include <aml.hpp>
#include <auxid/macros.hpp>
#include <base/print.hpp>
#include <platform.hpp>

namespace nos::xtloader
{
  // Must not allocate, as the heap may be what is broken.
  auto on_trap(const hal::trap::TrapInfo &info) -> void
  {
    base::write("\n[EXCEPTION]: ");
    base::write(info.name);
    base::write("\n    vector  ");
    base::write_hex(info.vector);
    base::write("\n    code    ");
    base::write_hex(info.code);
    base::write("\n    pc      ");
    base::write_hex(info.pc);
    base::write("\n    sp      ");
    base::write_hex(info.sp);
    base::write("\n    address ");
    base::write_hex(info.address);
    base::write("\n");
  }

  auto on_startup(u64 acpi_rsdp) -> void
  {
    if (acpi_rsdp == 0)
    {
      base::println("[XTLOADER]: the firmware has no ACPI");
      return;
    }
    // SAFETY: the loader passes what the firmware said. Its tables are mapped, and this only runs once.
    AU_UNSAFE const auto started = xt::acpi::start_aml(acpi_rsdp, platform::map_registers);
    if (started.is_err())
      base::println("[XTLOADER]: could not start ACPI");
    else
      base::println("[XTLOADER]: ACPI knows {} devices", xt::acpi::device_count());
  }
} // namespace nos::xtloader
