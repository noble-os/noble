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

namespace nos::hal::cpu
{
  using namespace au;

  // Stops this processor for good.
  [[noreturn]] auto halt() -> void;

  auto disable_interrupts() -> void;

  // A number that grows all the time, at a speed that depends on the processor.
  auto cycle_count() -> u64;

  // How much cycle_count() grows in a second. Can take some milliseconds to find out. If that is not possible, it is
  // more than any processor has, so that a wait takes too long but is never too short.
  auto cycle_frequency() -> u64;

  // Writes back what the data cache has of this memory, and forgets it. For memory that is about to be used with
  // another cache mode. Does nothing where enter() takes care of that.
  AU_NEEDS_TRUSTED("the memory is mapped")
  auto flush_data_cache(u64 address, u64 size) -> void;

  using EntryPoint = void (*)(void *argument);

  // Switches to the page tables and to the stack, and calls `entry`, which cannot return. Interrupts are off then. On
  // arm64, this also leaves EL2 for EL1.
  AU_NEEDS_TRUSTED("the tables map this code and `entry` where they are, and the stack, which nobody else uses")
  [[noreturn]] auto enter(const PageTables &tables, u64 stack_top, EntryPoint entry, void *argument) -> void;
} // namespace nos::hal::cpu
