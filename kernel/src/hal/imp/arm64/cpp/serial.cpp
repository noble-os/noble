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

#include <hal/serial.hpp>

#include <auxid/macros.hpp>
#include <base/acpi.hpp>
#include <hal/paging.hpp>

namespace nos::hal
{
  namespace
  {
    // Registers of a PL011.
    constexpr u64 DATA = 0x00;
    constexpr u64 FLAGS = 0x18;

    constexpr u32 FLAG_FULL = 1u << 5;

    constexpr u32 MAX_WAIT = 100000;

    AU_NEEDS_TRUSTED("there is such a register, and it is mapped as uncached")

    auto read_register(u64 address) -> u32
    {
      u32 value = 0;
      // SAFETY: the caller promises it. Some of these ports only allow to access 32 bits at once.
      AU_UNSAFE
      {
        __asm__ volatile("ldr %w0, [%1]" : "=r"(value) : "r"(address) : "memory");
      }
      return value;
    }

    AU_NEEDS_TRUSTED("there is such a register, it is mapped as uncached, and writing this does not break anything")

    auto write_register(u64 address, u32 value) -> void
    {
      // SAFETY: the caller promises it.
      AU_UNSAFE
      {
        __asm__ volatile("str %w0, [%1]" : : "r"(value), "r"(address) : "memory");
      }
    }
  } // namespace

  auto SerialPort::open(u64 acpi_rsdp) -> SerialPort
  {
    // SAFETY: the caller promises the tables, and a table with this signature is an Spcr.
    AU_UNSAFE
    {
      const u64 address = base::find_acpi_table(acpi_rsdp, base::SIG_SPCR);
      if (address == 0)
        return {};
      const auto &spcr = *reinterpret_cast<const base::Spcr *>(address);
      const auto type = spcr.interface_type;
      if (spcr.header.length < sizeof(base::Spcr) ||
          spcr.base_address.address_space_id != base::EAddressSpace::SystemMemory ||
          (type != base::ESerialInterface::Pl011 && type != base::ESerialInterface::Sbsa32Bit &&
           type != base::ESerialInterface::Sbsa))
        return {};
      return SerialPort(spcr.base_address.address);
    }
  }

  auto SerialPort::register_page() const -> u64
  {
    return m_address & ~(PAGE_SIZE - 1);
  }

  auto SerialPort::write(u8 byte) -> void
  {
    if (!is_open())
      return;
    // SAFETY: the firmware said that the port is there, and it is mapped as register_page() asks for.
    AU_UNSAFE
    {
      for (u32 i = 0; i < MAX_WAIT && (read_register(m_address + FLAGS) & FLAG_FULL) != 0; ++i)
        __asm__ volatile("yield");
      write_register(m_address + DATA, byte);
    }
  }
} // namespace nos::hal
