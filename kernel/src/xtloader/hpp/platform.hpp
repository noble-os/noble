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
#include <hal/paging.hpp>
#include <hal/serial.hpp>
#include <memory-manager.hpp>

namespace nos::xtloader::platform
{
  // The only one. Also what the containers of Auxid use, after install().
  auto memory() -> MemoryManager &AU_IN(static);

  auto install() -> void;

  // From now on, all that is printed goes to this port.
  auto set_console(const hal::SerialPort &port) -> void;

  // The page tables that map_registers() changes.
  auto set_page_tables(const hal::PageTables &tables) -> void;

  // Makes memory usable at its physical address. What is not mapped yet becomes uncached, as it can be the registers of
  // a device. False if that is not possible, as for the first page.
  [[nodiscard]] auto map_registers(u64 address, u64 size) -> bool;
} // namespace nos::xtloader::platform
