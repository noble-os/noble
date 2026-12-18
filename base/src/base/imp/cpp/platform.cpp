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