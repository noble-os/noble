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

#include <platform.hpp>

#include <auxid/macros.hpp>
#include <base/platform.hpp>
#include <hal/cpu.hpp>

namespace nos::xtloader::platform
{
  namespace
  {
    // SAFETY: interrupts are off and only one processor runs, so nothing else uses it during a call.
    AU_UNSAFE constinit MemoryManager g_memory{};

    struct XTLoaderPlatform
    {
      static auto alloc(size_t size, size_t align) -> void *AU_IN(static)
      {
        return memory().allocate(size, align);
      }

      AU_NEEDS_TRUSTED("ptr is null, or a block from alloc() that nobody uses again")

      static auto free(void *ptr) -> void
      {
        // SAFETY: the caller promises the same.
        AU_UNSAFE memory().free(ptr);
      }

      static auto write(StringView) -> void
      {
        // [IATODO] There is no console yet.
      }

      // An exception, so that a panic can be seen on the screen.
      [[noreturn]] static auto halt() -> void
      {
        __builtin_trap();
      }

      static auto random_seed() -> u64
      {
        u64 z = hal::cpu::cycle_count() + 0x9e3779b97f4a7c15ULL;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
      }
    };
  } // namespace

  // SAFETY: as above, so two that use it are never active at the same time.
  AU_UNSAFE auto memory() -> MemoryManager &AU_IN(static)
  {
    return g_memory;
  }

  auto install() -> void
  {
    base::platform::install<XTLoaderPlatform>();
  }
} // namespace nos::xtloader::platform

extern "C"
{
  // MSVC-ABI targets ref this
  int _fltused = 0; // NOLINT(readability-identifier-naming)
}
