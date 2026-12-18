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

#include <base/platform.hpp>

namespace nos::base::platform
{
  alloc_func_t g_alloc_func{nullptr};
  free_func_t g_free_func{nullptr};
  write_func_t g_write_func{nullptr};
  halt_func_t g_halt_func{nullptr};
  random_seed_func_t g_random_seed_func{nullptr};

  [[nodiscard]] auto is_installed() noexcept -> bool
  {
    return g_alloc_func != nullptr && g_free_func != nullptr && g_write_func != nullptr && g_halt_func != nullptr &&
           g_random_seed_func != nullptr;
  }

  auto install(alloc_func_t alloc, free_func_t free, write_func_t write, halt_func_t halt,
               random_seed_func_t random_seed) noexcept -> void
  {
    g_alloc_func = alloc;
    g_free_func = free;
    g_write_func = write;
    g_halt_func = halt;
    g_random_seed_func = random_seed;
  }
} // namespace nos::base::platform

#include <string.h>
#include <base/print.hpp>

namespace nos::base
{
  [[noreturn]] auto halt() noexcept -> void
  {
    if (platform::g_halt_func != nullptr)
      platform::g_halt_func();

    for (;;)
      __builtin_trap();
  }

  auto write(const char *text, size_t length) noexcept -> void
  {
    if (platform::g_write_func != nullptr && text != nullptr && length != 0)
      platform::g_write_func(text, length);
  }

  auto write(au::StringView text) noexcept -> void
  {
    write(text.data(), text.size());
  }

  auto write_cstr(const char *text) noexcept -> void
  {
    write(text, text != nullptr ? strlen(text) : 0);
  }

  auto write_u64(u64 value) noexcept -> void
  {
    char digits[10];
    size_t at = sizeof(digits);
    do
    {
      digits[--at] = static_cast<char>('0' + value % 10);
      value /= 10;
    } while (value != 0);
    write(&digits[at], sizeof(digits) - at);
  }
} // namespace nos::base

extern "C"
{
  using namespace nos::base;
  using namespace nos::base::platform;

  void *auxid_heap_alloc(size_t size, size_t align) noexcept
  {
    if (g_alloc_func == nullptr)
      return nullptr;
    return g_alloc_func(size, align);
  }

  void auxid_heap_free(void *ptr, size_t, size_t) noexcept
  {
    if (ptr != nullptr && g_free_func != nullptr)
      g_free_func(ptr);
  }

  void *auxid_heap_realloc(void *ptr, size_t old_size, size_t new_size, size_t align) noexcept
  {
    void *fresh = auxid_heap_alloc(new_size, align);
    if (fresh == nullptr)
      return nullptr;
    if (ptr != nullptr)
    {
      memcpy(fresh, ptr, old_size < new_size ? old_size : new_size);
      auxid_heap_free(ptr, old_size, align);
    }
    return fresh;
  }

  [[noreturn]] void auxid_panic(const char *msg, const char *file, au::u32 line) noexcept
  {
    write_cstr("\n[PANIC]: ");
    write_cstr(msg);
    write_cstr("\n    at ");
    write_cstr(file);
    write_cstr(":");
    write_u64(line);
    write_cstr("\n");
    halt();
  }

  au::u64 auxid_random_seed(void) noexcept
  {
    if (g_random_seed_func == nullptr)
      auxid_panic("auxid_random_seed: no platform installed", __FILE__, __LINE__);
    return g_random_seed_func();
  }

} // extern "C"