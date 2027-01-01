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

#include <screen.hpp>

#include <auxid/macros.hpp>
#include <base/framebuffer.hpp>

#include <span>

namespace nos::xtloader
{
  auto fill_rect(const base::xtloader::XTLoadInfo::Framebuffer &screen, u32 x, u32 y, u32 width, u32 height,
                 const Color &color) -> void
  {
    // SAFETY: the loader passes the framebuffer of the firmware, which has `stride` pixels of 32 bits for each row,
    // stays mapped, and is used by nobody else.
    AU_UNSAFE const std::span<u32> memory(reinterpret_cast<u32 *>(screen.base), usize{screen.stride} * screen.height);

    if (screen.is_bgr)
    {
      base::FramebufferBGRX fb(memory, screen.width, screen.height, screen.stride);
      fb.fill_pixels(x, y, width, height, color.blue, color.green, color.red);
    }
    else
    {
      base::FramebufferRGBX fb(memory, screen.width, screen.height, screen.stride);
      fb.fill_pixels(x, y, width, height, color.blue, color.green, color.red);
    }
  }

  auto fill_screen(const base::xtloader::XTLoadInfo::Framebuffer &screen, const Color &color) -> void
  {
    fill_rect(screen, 0, 0, screen.width, screen.height, color);
  }
} // namespace nos::xtloader
