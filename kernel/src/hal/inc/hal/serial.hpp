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

import auxid;

#include <auxid/macros.hpp>

namespace nos::hal
{
  using namespace au;

  // The first serial port: COM1 on amd64. On arm64, the one that the firmware uses, which has to be a PL011 or work
  // like one. Without a port, everything that is written to it is lost.
  class SerialPort final
  {
public:
    constexpr SerialPort() = default;

    // Finds the port, and sets it up: 115200 baud on amd64, and as the firmware left it on arm64.
    AU_NEEDS_TRUSTED(
        "acpi_rsdp is 0 or the address of the RSDP, whose tables are mapped, and nobody else uses the port")
    [[nodiscard]] static auto open(u64 acpi_rsdp) -> SerialPort;

    [[nodiscard]] constexpr auto is_open() const -> bool
    {
      return m_address != 0;
    }

    // The page with its registers, which has to stay mapped where it is, as uncached. 0 if it needs none.
    [[nodiscard]] auto register_page() const -> u64;

    // Waits until there is room for it, but not forever.
    auto write(u8 byte) -> void;

private:
    constexpr explicit SerialPort(u64 address) : m_address(address)
    {
    }

    u64 m_address = 0;
  };
} // namespace nos::hal
