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

  enum class EMemoryRegionType : u32
  {
    Reserved = 0,          // Anything that is not one of the others. Not to be touched.
    Usable = 1,            // Free from the start.
    BootReclaimable = 2,   // Was the firmware's until its boot services ended. The stack and the page tables that the
                           // XT loader starts with are in it, so it is free once both have been replaced.
    LoaderReclaimable = 3, // The loader, and all that XTLoadInfo leads to. Free once nothing of it is needed.
    XTLoader = 4,          // The image of the XT loader.
    AcpiReclaimable = 5,   // ACPI tables. Free once they have been read.
    AcpiNvs = 6,           // Has to be kept, also while the computer sleeps.
    FirmwareRuntime = 7,   // Code and data of the runtime services.
    Framebuffer = 8,
    Persistent = 9, // Keeps its contents without power.
    Bad = 10,       // Broken.
  };

  // Base and size are in bytes, and multiples of 4096.
  struct MemoryRegion
  {
    u64 base{};
    u64 size{};
    EMemoryRegionType type{EMemoryRegionType::Reserved};
    u32 reserved{};
  };

  static_assert(sizeof(MemoryRegion) == 24);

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

    // An array of MemoryRegion, made from the memory map. They are sorted by base and do not overlap, and neighbours of
    // the same type are one region. What is in no region is unknown to the firmware.
    struct MemoryRegions
    {
      usize base{};
      usize count{};
    };

    Framebuffer framebuffer{};
    MemoryMap memory_map{};
    MemoryRegions memory_regions{};
  };

  using EntryPoint = void(__cdecl *)(XTLoadInfo &data);
} // namespace nos::base::xtloader