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

namespace nos::xt::acpi
{
  using namespace au;

  // AML is the code of the firmware that describes its devices, and works with them. uACPI runs it. Only for one
  // processor with interrupts off, so the events of ACPI, such as the power button, never arrive.

  enum class EAmlError : u8
  {
    NoMemory,
    NotFound,
    WrongType, // There is something with that name, but its value is of another type.
    Failed,    // The tables or the code are broken. uACPI has printed the details.
  };

  // Makes memory usable at its physical address, as uncached if it is not mapped yet. False if that is not possible.
  using MapMemory = auto (*)(u64 address, u64 size) -> bool;

  // Loads the code from all tables, and lets it set up its devices. Everything below only works after this.
  AU_NEEDS_TRUSTED("rsdp is the address of the RSDP of the firmware, the heap works, and it was not called before")
  [[nodiscard]] auto start_aml(u64 rsdp, MapMemory map_memory) -> ResultT<void, EAmlError>;

  // The value of something with this path, such as "\\_SB.PCI0._BBN". Runs it first if it is a method without
  // arguments.
  [[nodiscard]] auto evaluate_integer(AU_NULL_TERMINATED const char *path) -> ResultT<u64, EAmlError>;

  // All devices that the firmware knows, even if they are not there at the moment.
  [[nodiscard]] auto device_count() -> u64;
} // namespace nos::xt::acpi
