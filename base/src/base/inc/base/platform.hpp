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

#include <concepts>

namespace nos::base::platform
{
  using namespace au;

  typedef void *(*alloc_func_t)(size_t size, size_t align);
  typedef void (*free_func_t)(void *ptr);
  typedef void (*write_func_t)(const char *text, size_t length);
  typedef void (*halt_func_t)();
  typedef u64 (*random_seed_func_t)();

  template<typename P>
  concept Platform = requires(size_t n, void *ptr, const char *text) {
    { P::alloc(n, n) } -> std::same_as<void *>;
    { P::free(ptr) } -> std::same_as<void>;
    { P::write(text, n) } -> std::same_as<void>;
    { P::halt() } -> std::same_as<void>;
    { P::random_seed() } -> std::same_as<u64>;
  };

  [[nodiscard]] auto is_installed() noexcept -> bool;

  auto install(alloc_func_t, free_func_t, write_func_t, halt_func_t, random_seed_func_t) noexcept -> void;

  template<Platform P> auto install() noexcept -> void
  {
    install([](size_t size, size_t align) -> void * { return P::alloc(size, align); }, [](void *ptr) { P::free(ptr); },
            [](const char *text, size_t length) { P::write(text, length); }, [] { P::halt(); },
            [] { return P::random_seed(); });
  }
} // namespace nos::base::platform