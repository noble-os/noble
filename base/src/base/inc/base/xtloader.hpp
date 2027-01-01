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

namespace nos::base::xtloader
{
  using namespace au;

  struct XTLoadInfo
  {
    struct Framebuffer
    {
      usize base{};
      u32 width{};
      u32 height{};
      u32 stride{};
      bool is_bgr{};
    };

    // What the firmware said about the memory when its boot services ended.
    struct MemoryMap
    {
      usize base{};
      usize size{};            // In bytes, of all descriptors together.
      usize descriptor_size{}; // From one descriptor to the next. Can be more than the size of the struct.
      u32 descriptor_version{};
    };

    Framebuffer framebuffer{};
    MemoryMap memory_map{};
  };

  using EntryPoint = void(__cdecl *)(XTLoadInfo &data);
} // namespace nos::base::xtloader