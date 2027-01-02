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

namespace nos::hal::trap
{
  using namespace au;

  // What the processor says about an exception.
  struct TrapInfo
  {
    StringView AU_IN(static) name{"unknown exception"};
    u64 vector{};  // The number of the exception on amd64, and the index in the vector table on arm64.
    u64 code{};    // The error code on amd64, and ESR_EL1 on arm64.
    u64 pc{};      // Where it happened.
    u64 sp{};      // The stack pointer at that time.
    u64 address{}; // The address that could not be used, if the exception is about one.
  };

  using Handler = void (*)(const TrapInfo &info);

  // Sets up the tables that the processor needs for exceptions: GDT, TSS and IDT on amd64, and the vector table on
  // arm64. Every exception is fatal: it calls `handler` on the stack of its own that ends at `stack_top`, so it also
  // works when the normal stack has overflowed, and then stops the processor. Interrupts have to stay off.
  AU_NEEDS_TRUSTED("the stack is mapped now and later, is aligned to 16 bytes, and nobody else uses it")
  auto install(Handler handler, u64 stack_top) -> void;
} // namespace nos::hal::trap
