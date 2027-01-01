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

#include <auxid/macros.hpp>
#include <base/framebuffer.hpp>
#include <base/xtloader.hpp>

#include <span>

namespace nos::xtloader
{
  using namespace au;

  auto draw(base::IFramebuffer &fb) -> void
  {
    fb.fill_pixels(200, 200, 250, 100, 0, 200, 10);
  }

  auto run(const base::xtloader::XTLoadInfo &load_info) -> void
  {
    const auto &info = load_info.framebuffer;

    // SAFETY: the loader passes the framebuffer of the firmware, which has `stride` pixels of 32 bits for each row, stays
    // mapped, and is used by nobody else.
    AU_UNSAFE const std::span<u32> memory(reinterpret_cast<u32 *>(info.base), usize{info.stride} * info.height);

    if (info.is_bgr)
    {
      base::FramebufferBGRX fb(memory, info.width, info.height, info.stride);
      draw(fb);
    }
    else
    {
      base::FramebufferRGBX fb(memory, info.width, info.height, info.stride);
      draw(fb);
    }
  }
} // namespace nos::xtloader

extern "C" void xt_loader_main(nos::base::xtloader::XTLoadInfo &load_info)
{
  nos::xtloader::run(load_info);
}
