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

#include <report.hpp>

#include <auxid/macros.hpp>
#include <hal/cpu.hpp>

namespace nos::hal::trap
{
  namespace
  {
    // SAFETY: only set_handler() and report() use it, on the only processor that runs. report() runs once.
    AU_UNSAFE constinit Handler g_handler = nullptr;
  } // namespace

  auto set_handler(Handler handler) -> void
  {
    // SAFETY: the only processor that runs is here, so nobody reads it meanwhile.
    AU_UNSAFE g_handler = handler;
  }

  auto report(const TrapInfo &info) -> void
  {
    Handler handler = nullptr;
    // SAFETY: interrupts are off. It is taken out, so that an exception in the handler does not call it again.
    AU_UNSAFE
    {
      handler = g_handler;
      g_handler = nullptr;
    }
    if (handler != nullptr)
      handler(info);
    cpu::halt();
  }
} // namespace nos::hal::trap
