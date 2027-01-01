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

#include <base/xtloader.hpp>

namespace nos::xtloader
{
  using namespace au;

  struct Color
  {
    u8 blue{};
    u8 green{};
    u8 red{};
  };

  // Needs the framebuffer to be mapped at its physical address.
  auto fill_rect(const base::xtloader::XTLoadInfo::Framebuffer &screen, u32 x, u32 y, u32 width, u32 height,
                 const Color &color) -> void;

  auto fill_screen(const base::xtloader::XTLoadInfo::Framebuffer &screen, const Color &color) -> void;
} // namespace nos::xtloader
