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

#include <auxid/macros.hpp>
#include <base/xtloader.hpp>
#include <hal/paging.hpp>

#include <span>

namespace nos::xtloader
{
  using namespace au;

  // Gives out pages of the usable regions, from the lowest address on. Nothing is ever freed.
  class AU_LIFETIME(memory) FrameAllocator final : public hal::IFrameSource
  {
public:
    explicit FrameAllocator(std::span<const base::xtloader::MemoryRegion> AU_IN(memory) regions) : m_regions(regions)
    {
    }

    // The address of `count` pages in a row, all zeros. None if no region has that many left.
    [[nodiscard]] auto allocate(u64 count) -> Option<u64>;

    auto allocate_frame() -> Option<u64> override
    {
      return allocate(1);
    }

private:
    // The first MiB is left alone: other processors on amd64 can only start there, and 0 is no valid pointer.
    static constexpr u64 LOWEST_ADDRESS = 0x100000;

    std::span<const base::xtloader::MemoryRegion> AU_IN(memory) m_regions;
    usize m_index = 0;           // Regions before this one are used up.
    u64 m_next = LOWEST_ADDRESS; // Everything below is used.
  };
} // namespace nos::xtloader
