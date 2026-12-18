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

#include <efi/efi.hpp>

namespace nos::loader::efi
{
  Handle g_ih{};
  SystemTable *g_st{};
  BootServices *g_bs{};
  RuntimeServices *g_rs{};

  auto initialize(Handle ih, SystemTable *st) -> void
  {
    g_ih = ih;
    g_st = st;
    g_bs = st->boot_services;
    g_rs = st->runtime_services;
  }

  auto exit_boot_services(Size map_key) -> void
  {
    if (!g_bs)
      return;

    g_st->boot_services->exit_boot_services(g_ih, map_key);
    g_bs = nullptr;
  }
} // namespace nos::loader::efi