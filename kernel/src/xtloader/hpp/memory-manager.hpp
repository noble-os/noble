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
#include <range-list.hpp>

#include <span>

namespace nos::xtloader
{
  using namespace au;

  // Gives out physical memory, as pages or as blocks of any size, and takes it back. All of it is used at its physical
  // address. Only for one processor with interrupts off. Freeing something wrong, such as a block twice, is a panic.
  class MemoryManager final : public hal::IFrameSource
  {
public:
    constexpr MemoryManager() = default;

    // Adds all regions of this type, without the first MiB: other processors on amd64 can only start there.
    AU_NEEDS_TRUSTED("the regions are mapped where they are, and nobody uses them any more")
    auto add_regions(std::span<const base::xtloader::MemoryRegion> regions, base::xtloader::EMemoryRegionType type)
        -> void;

    // The address of `count` pages in a row, which can contain anything. None if there are not that many.
    [[nodiscard]] auto allocate_pages(u64 count) -> Option<u64>;

    // Can also free a part of what allocate_pages() gave.
    AU_NEEDS_TRUSTED("the pages are from allocate_pages(), and nobody uses them any more")
    auto free_pages(u64 address, u64 count) -> void;

    // One page of zeros.
    [[nodiscard]] auto allocate_frame() -> Option<u64> override;

    // A block of memory, which can contain anything. Null if there is not enough. `align` is a power of two.
    [[nodiscard]] auto allocate(usize size, usize align) -> void *AU_IN(static);

    AU_NEEDS_TRUSTED("block is null, or from allocate(), and nobody uses it any more")
    auto free(void *block) -> void;

    // Without what the blocks have taken, even if it is not in use at the moment.
    [[nodiscard]] auto free_page_count() const -> u64
    {
      return m_pages.free_size() / hal::PAGE_SIZE;
    }

private:
    static constexpr u64 BLOCK_UNIT = 32;

    RangeList m_pages{hal::PAGE_SIZE};
    RangeList m_blocks{BLOCK_UNIT}; // Grows with pages, and keeps them.
  };
} // namespace nos::xtloader
