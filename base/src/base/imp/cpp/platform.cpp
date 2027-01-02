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

#include <auxid/freestanding.hpp>
#include <auxid/macros.hpp>
#include <base/platform.hpp>
#include <base/print.hpp>

#include <string.h>

#include <array>
#include <span>

namespace nos::base::platform
{
  namespace
  {
    struct Hooks
    {
      alloc_func_t alloc{nullptr};
      free_func_t free{nullptr};
      write_func_t write{nullptr};
      halt_func_t halt{nullptr};
      random_seed_func_t random_seed{nullptr};
    };

    // SAFETY: only install() changes it, which runs before any other processor is started. Everything else gets a copy.
    AU_UNSAFE constinit Hooks g_hooks{};

    [[nodiscard]] auto hooks() noexcept -> Hooks
    {
      // SAFETY: only a copy leaves, and install() is not running.
      AU_UNSAFE return g_hooks;
    }
  } // namespace

  [[nodiscard]] auto is_installed() noexcept -> bool
  {
    const Hooks h = hooks();
    return h.alloc != nullptr && h.free != nullptr && h.write != nullptr && h.halt != nullptr &&
           h.random_seed != nullptr;
  }

  auto install(alloc_func_t alloc, free_func_t free, write_func_t write, halt_func_t halt,
               random_seed_func_t random_seed) noexcept -> void
  {
    // SAFETY: called at the start, when this is the only code that runs, and nobody has a reference to it.
    AU_UNSAFE g_hooks = Hooks{alloc, free, write, halt, random_seed};
  }
} // namespace nos::base::platform

namespace nos::base
{
  [[noreturn]] auto halt() noexcept -> void
  {
    const auto stop = platform::hooks().halt;
    if (stop != nullptr)
      stop();

    for (;;)
      __builtin_trap();
  }

  auto write(au::StringView text) noexcept -> void
  {
    const auto put = platform::hooks().write;
    if (put != nullptr && !text.empty())
      put(text);
  }

  auto write_cstr(AU_NULL_TERMINATED const char *text) noexcept -> void
  {
    if (text != nullptr)
      write(au::StringView(text));
  }

  auto write_u64(u64 value) noexcept -> void
  {
    std::array<char, 20> digits{}; // As many as the largest u64 has.
    size_t at = digits.size();
    do
    {
      digits[--at] = static_cast<char>('0' + value % 10);
      value /= 10;
    } while (value != 0);
    write(au::StringView(std::span<const char>(digits).subspan(at)));
  }

  auto write_hex(u64 value) noexcept -> void
  {
    std::array<char, 18> text{'0', 'x'};
    for (size_t at = text.size(); at > 2; value >>= 4)
    {
      const auto digit = static_cast<char>(value & 0xf);
      text[--at] = static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10);
    }
    write(au::StringView(std::span<const char>(text)));
  }
} // namespace nos::base

extern "C"
{
  using namespace nos::base;
  using namespace nos::base::platform;

  void *auxid_heap_alloc(size_t size, size_t align) noexcept
  {
    const auto alloc = hooks().alloc;
    if (alloc == nullptr)
      return nullptr;
    return alloc(size, align);
  }

  AU_NEEDS_TRUSTED("ptr is null, or a block of this heap that nobody uses again")

  void auxid_heap_free(void *ptr, size_t, size_t) noexcept
  {
    const auto free = hooks().free;
    if (ptr != nullptr && free != nullptr)
      free(ptr);
  }

  AU_NEEDS_TRUSTED("ptr is null, or a block of this heap with old_size bytes that nobody uses again")

  void *auxid_heap_realloc(void *ptr, size_t old_size, size_t new_size, size_t align) noexcept
  {
    void *fresh = auxid_heap_alloc(new_size, align);
    if (fresh == nullptr)
      return nullptr;
    if (ptr != nullptr)
    {
      // SAFETY: both blocks have at least the smaller of the two sizes, and the new one is not a part of the old one.
      // The caller gives up the old one.
      AU_UNSAFE
      {
        memcpy(fresh, ptr, old_size < new_size ? old_size : new_size);
        auxid_heap_free(ptr, old_size, align);
      }
    }
    return fresh;
  }

  [[noreturn]] void auxid_panic(AU_NULL_TERMINATED const char *msg, AU_NULL_TERMINATED const char *file,
                                au::u32 line) noexcept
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
    const auto random_seed = hooks().random_seed;
    if (random_seed == nullptr)
      auxid_panic("auxid_random_seed: no platform installed", __FILE__, __LINE__);
    return random_seed();
  }

} // extern "C"
