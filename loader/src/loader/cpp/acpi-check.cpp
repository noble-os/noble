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

#include <acpi-check.hpp>

#include <acpi.hpp>
#include <auxid/macros.hpp>
#include <efi/efi.hpp>

namespace nos::loader
{
  namespace acpi = xt::acpi;

  auto check_acpi() -> ResultT<u64, String>
  {
    u64 rsdp = efi::find_configuration_table(efi::ACPI_20_TABLE_GUID);
    if (rsdp == 0)
      rsdp = efi::find_configuration_table(efi::ACPI_TABLE_GUID);

    // SAFETY: the address is from the firmware, which has all memory mapped where it is.
    AU_UNSAFE
    {
      // Some firmware has an RSDP even if ACPI is turned off, but nothing useful behind it.
      if (rsdp == 0 || acpi::find_table(rsdp, acpi::SIG_FADT) == 0)
        return fail(String("NobleOS needs ACPI, which the firmware of this computer does not provide.\n"
                           "If the firmware settings have an option for ACPI, turn it on."));
      if (acpi::find_mcfg_entries(rsdp).empty())
        return fail(String("NobleOS needs PCI Express. This computer is too old, or its firmware does not say where\n"
                           "the PCI Express configuration space is (there is no ACPI MCFG table)."));
    }
    return rsdp;
  }
} // namespace nos::loader
