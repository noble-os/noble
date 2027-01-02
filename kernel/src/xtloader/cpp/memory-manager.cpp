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

#include <memory-manager.hpp>

#include <auxid/macros.hpp>

#include <string.h>

namespace nos::xtloader
{
  namespace
  {
    constexpr u64 LOWEST_ADDRESS = 0x100000;

    // Blocks from this size on have pages of their own, which are free for everything again after them.
    constexpr u64 LARGE_SIZE = 32 * 1024;

    // How much the memory for the smaller ones grows at once.
    constexpr u64 GROW_PAGE_COUNT = 16;

    constexpr u64 HEADER_CHECK = 0x6b636f6c42544e58;

    // Right before each block.
    struct BlockHeader
    {
      u64 base{}; // Where the memory of the block starts, with this header and what the alignment skips.
      u64 size{}; // Of all of it.
      u64 check{};
      u64 reserved{};
    };

    constexpr auto header_check(u64 base, u64 size) -> u64
    {
      return base ^ (size << 1) ^ HEADER_CHECK;
    }

    constexpr auto round_up(u64 value, u64 unit) -> u64
    {
      AU_EXAMPLE(round_up(1, 32) == 32);
      AU_EXAMPLE(round_up(64, 32) == 64);

      return (value + unit - 1) & ~(unit - 1);
    }
  } // namespace

  auto MemoryManager::add_regions(std::span<const base::xtloader::MemoryRegion> regions,
                                  base::xtloader::EMemoryRegionType type) -> void
  {
    for (const auto &region : regions)
    {
      const u64 end = region.base + region.size;
      const u64 start = region.base < LOWEST_ADDRESS ? LOWEST_ADDRESS : region.base;
      if (region.type != type || start >= end)
        continue;
      // SAFETY: the caller promises that the region is free.
      AU_UNSAFE if (!m_pages.put(start, end - start)) panic("a region was added twice, or is not made of pages");
    }
  }

  auto MemoryManager::allocate_pages(u64 count) -> Option<u64>
  {
    AU_ENSURES(address, !address || *address % hal::PAGE_SIZE == 0);

    if (count > ~u64{0} / hal::PAGE_SIZE)
      return {};
    return m_pages.take(count * hal::PAGE_SIZE);
  }

  auto MemoryManager::free_pages(u64 address, u64 count) -> void
  {
    // SAFETY: the caller promises that nobody uses them. The list notices it if they are free already.
    AU_UNSAFE if (count > ~u64{0} / hal::PAGE_SIZE || !m_pages.put(address, count * hal::PAGE_SIZE))
        panic("freed pages that were not allocated");
  }

  auto MemoryManager::allocate_frame() -> Option<u64>
  {
    const auto frame = allocate_pages(1);
    // SAFETY: the page was just allocated, and is mapped where it is.
    AU_UNSAFE if (frame) memset(reinterpret_cast<void *>(*frame), 0, hal::PAGE_SIZE);
    return frame;
  }

  auto MemoryManager::allocate(usize size, usize align) -> void *AU_IN(static)
  {
    static_assert(sizeof(BlockHeader) == BLOCK_UNIT);

    // With a larger alignment, the block starts later, by less than that.
    const u64 skipped = align > BLOCK_UNIT ? align - BLOCK_UNIT : 0;
    constexpr u64 max_size = u64{1} << 47;
    if (size > max_size || skipped > max_size)
      return nullptr;
    u64 total = round_up(size + sizeof(BlockHeader) + skipped, BLOCK_UNIT);

    Option<u64> base;
    if (total >= LARGE_SIZE)
    {
      total = round_up(total, hal::PAGE_SIZE);
      base = m_pages.take(total);
    }
    else
    {
      base = m_blocks.take(total);
      if (!base)
      {
        constexpr u64 grow_size = GROW_PAGE_COUNT * hal::PAGE_SIZE;
        static_assert(grow_size >= LARGE_SIZE);
        const auto pages = m_pages.take(grow_size);
        if (!pages)
          return nullptr;
        // SAFETY: the pages were just allocated, and only the list gets them.
        AU_UNSAFE if (!m_blocks.put(*pages, grow_size)) panic("the list of free blocks is damaged");
        base = m_blocks.take(total);
      }
    }
    if (!base)
      return nullptr;

    const u64 address = round_up(*base + sizeof(BlockHeader), align > BLOCK_UNIT ? align : BLOCK_UNIT);
    // SAFETY: the memory was just allocated, and has room for the header, what is skipped, and the block.
    AU_UNSAFE
    {
      reinterpret_cast<BlockHeader *>(address)[-1] = {
          .base = *base, .size = total, .check = header_check(*base, total)};
      return reinterpret_cast<void *>(address);
    }
  }

  auto MemoryManager::free(void *block) -> void
  {
    if (block == nullptr)
      return;

    // SAFETY: the caller promises that the block is from allocate(), which put a header right before it.
    AU_UNSAFE
    {
      BlockHeader &header = static_cast<BlockHeader *>(block)[-1];
      const u64 base = header.base;
      const u64 size = header.size;
      if (header.check != header_check(base, size))
        panic("freed a block that was not allocated, or something wrote over its header");
      header.check = 0; // So that freeing it again is noticed.

      RangeList &list = size >= LARGE_SIZE ? m_pages : m_blocks;
      if (!list.put(base, size))
        panic("the list of free blocks is damaged");
    }
  }
} // namespace nos::xtloader
