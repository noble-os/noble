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

  inline constexpr usize ROOT_COUNT = 1;
  inline constexpr u64 ADDRESS_MASK = 0x000ffffffffff000;

  inline constexpr u64 ENTRY_PRESENT = u64{1} << 0;
  inline constexpr u64 ENTRY_WRITE = u64{1} << 1;
  inline constexpr u64 ENTRY_PWT = u64{1} << 3;
  inline constexpr u64 ENTRY_PCD = u64{1} << 4;
  inline constexpr u64 ENTRY_ACCESSED = u64{1} << 5;
  inline constexpr u64 ENTRY_DIRTY = u64{1} << 6;
  inline constexpr u64 ENTRY_LARGE = u64{1} << 7;
  inline constexpr u64 ENTRY_NO_EXECUTE = u64{1} << 63;

  // What PWT (1) and PCD (2) of an entry select: 0 write-back, 1 write-combining, 2 uncached unless the MTRRs say
  // write-combining, and 3 uncached. The rest is not used.
  inline constexpr u64 PAT = 0x0407050600070106;

  constexpr auto root_index(u64) -> usize
  {
    return 0;
  }

  constexpr auto is_present(u64 entry) -> bool
  {
    return (entry & ENTRY_PRESENT) != 0;
  }

  // Not for an entry of the last level, where the bit means something else.
  constexpr auto is_table(u64 entry) -> bool
  {
    return is_present(entry) && (entry & ENTRY_LARGE) == 0;
  }

  constexpr auto table_entry(u64 table) -> u64
  {
    return table | ENTRY_PRESENT | ENTRY_WRITE;
  }

  constexpr auto cache_bits(ECache cache) -> u64
  {
    AU_EXAMPLE(cache_bits(ECache::WriteCombining) == ENTRY_PWT);

    switch (cache)
    {
    case ECache::WriteBack:
      return 0;
    case ECache::WriteCombining:
      return ENTRY_PWT;
    case ECache::Uncached:
      return ENTRY_PCD | ENTRY_PWT;
    }
    return ENTRY_PCD | ENTRY_PWT;
  }

  constexpr auto leaf_entry(u64 address, const PageAccess &access, bool is_last_level) -> u64
  {
    AU_EXAMPLE(leaf_entry(0x1000, {.write = true}, true) == 0x8000000000001063);
    AU_EXAMPLE(leaf_entry(0x200000, {.execute = true}, false) == 0x2000e1);

    return address | ENTRY_PRESENT | ENTRY_ACCESSED | ENTRY_DIRTY | cache_bits(access.cache) |
           (access.write ? ENTRY_WRITE : 0) | (access.execute ? 0 : ENTRY_NO_EXECUTE) |
           (is_last_level ? 0 : ENTRY_LARGE);
  }

  // Waits until the processor sees new entries.
  inline auto finish_entries() -> void
  {
    // Nothing to do: it never keeps an entry that was not present.
  }
} // namespace nos::hal::arch
