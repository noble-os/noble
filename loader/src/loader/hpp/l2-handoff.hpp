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

#include <efi/efi.hpp>
#include <base/framebuffer.hpp>

namespace nos::loader::base
{
  using namespace au;

  struct L2HandoffData
  {
    efi::GraphicsOutputProtocol *gop{};
    nos::base::IFramebuffer *fb{};
    u8 *logo_mark_pix_data{};
  };
} // namespace nos::loader::base
