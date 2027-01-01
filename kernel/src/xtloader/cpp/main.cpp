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

#include <base/framebuffer.hpp>
#include <base/xtloader.hpp>

using namespace au;

extern "C" void xt_loader_main(nos::base::xtloader::XTLoadInfo load_info)
{
  nos::base::FramebufferRGBX _fb_rgb{Span<u32>(reinterpret_cast<u32 *>(load_info.framebuffer.base),
                                               load_info.framebuffer.width * load_info.framebuffer.height * 4),
                                     load_info.framebuffer.width, load_info.framebuffer.height,
                                     load_info.framebuffer.stride};
  nos::base::FramebufferBGRX _fb_bgr{Span<u32>(reinterpret_cast<u32 *>(load_info.framebuffer.base),
                                               load_info.framebuffer.width * load_info.framebuffer.height * 4),
                                     load_info.framebuffer.width, load_info.framebuffer.height,
                                     load_info.framebuffer.stride};
  nos::base::IFramebuffer *fb =
      load_info.framebuffer.is_bgr ? (nos::base::IFramebuffer *) &_fb_bgr : (nos::base::IFramebuffer *) &_fb_rgb;

  fb->fill_pixels(200, 200, 250, 100, 0, 200, 10);
}
