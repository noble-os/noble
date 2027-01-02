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

#include <hal/paging.hpp>

#include <arch/paging.hpp>
#include <auxid/macros.hpp>

namespace nos::hal
{
  namespace
  {
    constexpr usize ENTRY_COUNT = 512;
    constexpr u32 TOP_LEVEL = 3;
    constexpr u32 MAX_LEAF_LEVEL = 2;

    // How much one entry of a table maps. Level 0 is the last one, with pages of 4 KiB.
    constexpr auto entry_size(u32 level) -> u64
    {
      AU_EXAMPLE(entry_size(0) == 4096);
      AU_EXAMPLE(entry_size(2) == u64{1} << 30);

      return u64{1} << (12 + 9 * level);
    }

    constexpr auto entry_index(u64 virtual_address, u32 level) -> usize
    {
      AU_EXAMPLE(entry_index(0x3000, 0) == 3);
      AU_EXAMPLE(entry_index(0xffffffff80000000, 3) == 511);

      return (virtual_address / entry_size(level)) % ENTRY_COUNT;
    }

    // With 48 bits, bit 47 is repeated up to bit 63. Both architectures have these addresses.
    constexpr auto is_canonical(u64 address) -> bool
    {
      AU_EXAMPLE(is_canonical(0x00007fffffffffff));
      AU_EXAMPLE(!is_canonical(0x0000800000000000));
      AU_EXAMPLE(is_canonical(0xffff800000000000));

      const u64 top = address >> 47;
      return top == 0 || top == 0x1ffff;
    }

    constexpr auto is_range_ok(u64 address, u64 size) -> bool
    {
      AU_EXAMPLE(is_range_ok(0xfffffffffffff000, 0x1000));
      AU_EXAMPLE(!is_range_ok(0x00007ffffffff000, 0x2000));

      const u64 last = address + (size - 1);
      return last >= address && is_canonical(address) && is_canonical(last) && (address >> 63) == (last >> 63);
    }

    constexpr auto leaf_level(u64 virtual_address, u64 physical_address, u64 size) -> u32
    {
      AU_EXAMPLE(leaf_level(0x200000, 0x200000, 0x200000) == 1);
      AU_EXAMPLE(leaf_level(0x200000, 0x201000, 0x200000) == 0);

      for (u32 level = MAX_LEAF_LEVEL; level > 0; --level)
        if (((virtual_address | physical_address) & (entry_size(level) - 1)) == 0 && size >= entry_size(level))
          return level;
      return 0;
    }

    AU_NEEDS_TRUSTED("there is a page table at the address, and index is less than ENTRY_COUNT")

    auto read_entry(u64 table, usize index) -> u64
    {
      // SAFETY: the caller promises that the entry is there. The processor can use it too, so it is read at once.
      AU_UNSAFE return __atomic_load_n(reinterpret_cast<const u64 *>(table) + index, __ATOMIC_RELAXED);
    }

    AU_NEEDS_TRUSTED(
        "there is a page table at the address that nobody else changes, and index is less than ENTRY_COUNT")

    auto write_entry(u64 table, usize index, u64 entry) -> void
    {
      // SAFETY: the caller promises that the entry is there. What it leads to is written before it.
      AU_UNSAFE __atomic_store_n(reinterpret_cast<u64 *>(table) + index, entry, __ATOMIC_RELEASE);
    }
  } // namespace

  auto PageTables::create(IFrameSource &frames) -> ResultT<PageTables, EMapError>
  {
    PageTables tables;
    for (usize i = 0; i < arch::ROOT_COUNT; ++i)
    {
      const auto frame = frames.allocate_frame();
      if (!frame)
        return fail(EMapError::NoMemory);
      tables.m_roots[i] = *frame;
    }
    return tables;
  }

  auto PageTables::map(IFrameSource &frames, u64 virtual_address, u64 physical_address, u64 size,
                       const PageAccess &access) -> ResultT<void, EMapError>
  {
    if (size == 0)
      return {};
    if (((virtual_address | physical_address | size) & (PAGE_SIZE - 1)) != 0 || !is_range_ok(virtual_address, size) ||
        physical_address > arch::ADDRESS_MASK || size - 1 > arch::ADDRESS_MASK - physical_address)
      return fail(EMapError::BadAddress);

    while (size != 0)
    {
      const u32 leaf = leaf_level(virtual_address, physical_address, size);

      u64 table = m_roots[arch::root_index(virtual_address)];
      for (u32 level = TOP_LEVEL; level > leaf; --level)
      {
        const usize index = entry_index(virtual_address, level);
        // SAFETY: it is a root, or what an entry for a table has. Only this object changes its tables.
        AU_UNSAFE u64 entry = read_entry(table, index);
        if (!arch::is_present(entry))
        {
          const auto frame = frames.allocate_frame();
          if (!frame)
            return fail(EMapError::NoMemory);
          entry = arch::table_entry(*frame);
          // SAFETY: as above.
          AU_UNSAFE write_entry(table, index, entry);
        }
        else if (!arch::is_table(entry))
        {
          return fail(EMapError::AlreadyMapped);
        }
        table = entry & arch::ADDRESS_MASK;
      }

      const usize index = entry_index(virtual_address, leaf);
      // SAFETY: as above.
      AU_UNSAFE
      {
        if (arch::is_present(read_entry(table, index)))
          return fail(EMapError::AlreadyMapped);
        write_entry(table, index, arch::leaf_entry(physical_address, access, leaf == 0));
      }

      virtual_address += entry_size(leaf);
      physical_address += entry_size(leaf);
      size -= entry_size(leaf);
    }
    arch::finish_entries();
    return {};
  }
} // namespace nos::hal
