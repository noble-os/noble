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
#include <hal/paging.hpp>

namespace nos::hal::arch
{
  using namespace au;

  inline constexpr usize ROOT_COUNT = 2;
  inline constexpr u64 ADDRESS_MASK = 0x0000fffffffff000;

  inline constexpr u64 ENTRY_PRESENT = u64{1} << 0;
  inline constexpr u64 ENTRY_TABLE_OR_PAGE = u64{1} << 1; // Not set for a large page.
  inline constexpr u64 ENTRY_READ_ONLY = u64{1} << 7;
  inline constexpr u64 ENTRY_INNER_SHAREABLE = u64{3} << 8;
  inline constexpr u64 ENTRY_ACCESSED = u64{1} << 10;
  inline constexpr u64 ENTRY_NO_KERNEL_EXECUTE = u64{1} << 53;
  inline constexpr u64 ENTRY_NO_USER_EXECUTE = u64{1} << 54;

  // MAIR_EL1, with what bits 2 to 4 of an entry select: 0 write-back, 1 device memory, and 2 not cached, which allows
  // to combine writes.
  inline constexpr u64 MAIR = 0x4400ff;

  // 0 is TTBR0_EL1, for the lower half of the addresses, and 1 is TTBR1_EL1.
  constexpr auto root_index(u64 virtual_address) -> usize
  {
    return virtual_address >> 63;
  }

  constexpr auto is_present(u64 entry) -> bool
  {
    return (entry & ENTRY_PRESENT) != 0;
  }

  // Not for an entry of the last level, where the bit means something else.
  constexpr auto is_table(u64 entry) -> bool
  {
    return is_present(entry) && (entry & ENTRY_TABLE_OR_PAGE) != 0;
  }

  constexpr auto table_entry(u64 table) -> u64
  {
    return table | ENTRY_PRESENT | ENTRY_TABLE_OR_PAGE;
  }

  constexpr auto cache_bits(ECache cache) -> u64
  {
    AU_EXAMPLE(cache_bits(ECache::WriteCombining) == 0x308);

    switch (cache)
    {
    case ECache::WriteBack:
      return ENTRY_INNER_SHAREABLE;
    case ECache::WriteCombining:
      return (u64{2} << 2) | ENTRY_INNER_SHAREABLE;
    case ECache::Uncached:
      return u64{1} << 2;
    }
    return u64{1} << 2;
  }

  constexpr auto leaf_entry(u64 address, const PageAccess &access, bool is_last_level) -> u64
  {
    AU_EXAMPLE(leaf_entry(0x1000, {.write = true}, true) == 0x0060000000001703);
    AU_EXAMPLE(leaf_entry(0x200000, {.execute = true}, false) == 0x0040000000200781);

    return address | ENTRY_PRESENT | ENTRY_ACCESSED | ENTRY_NO_USER_EXECUTE | cache_bits(access.cache) |
           (access.write ? 0 : ENTRY_READ_ONLY) | (access.execute ? 0 : ENTRY_NO_KERNEL_EXECUTE) |
           (is_last_level ? ENTRY_TABLE_OR_PAGE : 0);
  }

  // Waits until the processor sees new entries.
  inline auto finish_entries() -> void
  {
    // SAFETY: only waits.
    AU_UNSAFE
    {
      __asm__ volatile("dsb ishst\n\tisb" : : : "memory");
    }
  }
} // namespace nos::hal::arch
