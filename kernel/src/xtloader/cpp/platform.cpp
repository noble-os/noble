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
    // SAFETY: as above.
    AU_UNSAFE constinit hal::SerialPort g_console{};
    // SAFETY: as above.
    AU_UNSAFE constinit Option<hal::PageTables> g_page_tables{};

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

      static auto write(StringView text) -> void
      {
        // SAFETY: only this function uses it after set_console(). An exception in the middle of it also gets here,
        // which is fine, as each byte is on its own.
        AU_UNSAFE
        {
          for (const char c : text)
          {
            if (c == '\n')
              g_console.write('\r');
            g_console.write(static_cast<u8>(c));
          }
        }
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

  auto set_console(const hal::SerialPort &port) -> void
  {
    // SAFETY: nothing prints meanwhile.
    AU_UNSAFE g_console = port;
  }

  auto set_page_tables(const hal::PageTables &tables) -> void
  {
    // SAFETY: nothing maps meanwhile.
    AU_UNSAFE g_page_tables = tables;
  }

  auto map_registers(u64 address, u64 size) -> bool
  {
    AU_ENSURES(mapped, !mapped || size == 0 || address >= hal::PAGE_SIZE);

    if (size == 0)
      return true;
    const u64 last = address + (size - 1);
    if (address < hal::PAGE_SIZE || last < address)
      return false;

    // SAFETY: as above, so nothing else maps meanwhile.
    AU_UNSAFE
    {
      if (!g_page_tables)
        return false;
      // One by one, as some of them can be mapped.
      const u64 count = last / hal::PAGE_SIZE - address / hal::PAGE_SIZE + 1;
      for (u64 i = 0; i < count; ++i)
      {
        const u64 page = (address / hal::PAGE_SIZE + i) * hal::PAGE_SIZE;
        const auto result =
            g_page_tables->map(memory(), page, page, hal::PAGE_SIZE, {.write = true, .cache = hal::ECache::Uncached});
        if (result.is_err() && result.unwrap_err() != hal::EMapError::AlreadyMapped)
          return false;
      }
    }
    return true;
  }
} // namespace nos::xtloader::platform

extern "C"
{
  // MSVC-ABI targets ref this
  int _fltused = 0; // NOLINT(readability-identifier-naming)
}
