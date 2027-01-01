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

#include <memory-regions.hpp>

#include <auxid/macros.hpp>

#include <array>

namespace nos::loader
{
  namespace
  {
    constexpr u64 PAGE_MASK = efi::PAGE_SIZE - 1;
    constexpr u64 LAST_PAGE = ~PAGE_MASK;

    // From the least to the most careful. Where the firmware reports memory twice, the later type wins.
    constexpr EMemoryRegionType FIRMWARE_TYPES[] = {
        EMemoryRegionType::Usable,          EMemoryRegionType::BootReclaimable, EMemoryRegionType::LoaderReclaimable,
        EMemoryRegionType::AcpiReclaimable, EMemoryRegionType::Persistent,      EMemoryRegionType::AcpiNvs,
        EMemoryRegionType::FirmwareRuntime, EMemoryRegionType::Reserved,        EMemoryRegionType::Bad,
    };

    constexpr auto region_type(efi::EMemoryType type) -> EMemoryRegionType
    {
      AU_EXAMPLE(region_type(efi::EMemoryType::ConventionalMemory) == EMemoryRegionType::Usable);
      AU_EXAMPLE(region_type(efi::EMemoryType::MemoryMappedIO) == EMemoryRegionType::Reserved);

      switch (type)
      {
      case efi::EMemoryType::ConventionalMemory:
        return EMemoryRegionType::Usable;
      case efi::EMemoryType::BootServicesCode:
      case efi::EMemoryType::BootServicesData:
        return EMemoryRegionType::BootReclaimable;
      case efi::EMemoryType::LoaderCode:
      case efi::EMemoryType::LoaderData:
        return EMemoryRegionType::LoaderReclaimable;
      case efi::EMemoryType::ACPIReclaimMemory:
        return EMemoryRegionType::AcpiReclaimable;
      case efi::EMemoryType::ACPIMemoryNVS:
        return EMemoryRegionType::AcpiNvs;
      case efi::EMemoryType::RuntimeServicesCode:
      case efi::EMemoryType::RuntimeServicesData:
        return EMemoryRegionType::FirmwareRuntime;
      case efi::EMemoryType::PersistentMemory:
        return EMemoryRegionType::Persistent;
      case efi::EMemoryType::UnusableMemory:
        return EMemoryRegionType::Bad;
      case efi::EMemoryType::ReservedMemoryType:
      case efi::EMemoryType::MemoryMappedIO:
      case efi::EMemoryType::MemoryMappedIOPortSpace:
      case efi::EMemoryType::PalCode:
      case efi::EMemoryType::UnacceptedMemoryType:
      case efi::EMemoryType::MaxMemoryType:
        return EMemoryRegionType::Reserved;
      }
      return EMemoryRegionType::Reserved; // The types that vendors make up.
    }

    constexpr auto page_floor(u64 address) -> u64
    {
      AU_EXAMPLE(page_floor(0x1fff) == 0x1000);

      return address & ~PAGE_MASK;
    }

    // Stops at the last page, where rounding up would wrap around.
    constexpr auto page_ceil(u64 address) -> u64
    {
      AU_EXAMPLE(page_ceil(0x1001) == 0x2000);
      AU_EXAMPLE(page_ceil(0x1000) == 0x1000);

      return address > LAST_PAGE ? LAST_PAGE : (address + PAGE_MASK) & ~PAGE_MASK;
    }

    // Regions in the order of their addresses, which never overlap.
    class AU_LIFETIME(memory) RegionList final
    {
  public:
      constexpr explicit RegionList(std::span<MemoryRegion> AU_IN(memory) storage) : m_storage(storage)
      {
      }

      [[nodiscard]] constexpr auto count() const -> usize
      {
        return m_count;
      }

      // Puts a region over what is there. Whole pages only: free memory shrinks to them, and the rest grows. False if
      // there is no room.
      [[nodiscard]] constexpr auto paint(u64 base, u64 size, EMemoryRegionType type) -> bool
      {
        const u64 limit = size > ~u64{0} - base ? ~u64{0} : base + size;
        const bool is_free = type == EMemoryRegionType::Usable;
        const u64 begin = is_free ? page_ceil(base) : page_floor(base);
        const u64 end = is_free ? page_floor(limit) : page_ceil(limit);
        if (size == 0 || begin >= end)
          return true;

        // [first, last) are the regions that it touches.
        usize first = 0;
        while (first < m_count && end_of(m_storage[first]) <= begin)
          ++first;
        usize last = first;
        while (last < m_count && m_storage[last].base < end)
          ++last;

        // What sticks out of it on both sides stays.
        MemoryRegion before{};
        MemoryRegion after{};
        if (first < last)
        {
          const MemoryRegion left = m_storage[first];
          const MemoryRegion right = m_storage[last - 1];
          if (left.base < begin)
            before = {.base = left.base, .size = begin - left.base, .type = left.type};
          if (end_of(right) > end)
            after = {.base = end, .size = end_of(right) - end, .type = right.type};
        }

        const usize added = usize{1} + (before.size != 0 ? 1 : 0) + (after.size != 0 ? 1 : 0);
        const usize new_count = m_count - (last - first) + added;
        if (new_count > m_storage.size())
          return false;
        move_tail(last, first + added);
        m_count = new_count;

        usize at = first;
        if (before.size != 0)
          m_storage[at++] = before;
        m_storage[at++] = {.base = begin, .size = end - begin, .type = type};
        if (after.size != 0)
          m_storage[at] = after;
        return true;
      }

      // Makes one region of neighbours of the same type.
      constexpr auto merge() -> void
      {
        usize merged = 0;
        for (usize i = 0; i < m_count; ++i)
        {
          const MemoryRegion region = m_storage[i];
          if (merged != 0 && m_storage[merged - 1].type == region.type && end_of(m_storage[merged - 1]) == region.base)
            m_storage[merged - 1].size += region.size;
          else
            m_storage[merged++] = region;
        }
        m_count = merged;
      }

  private:
      static constexpr auto end_of(const MemoryRegion &region) -> u64
      {
        return region.base + region.size;
      }

      // Moves the regions from index `from` on to index `to`.
      constexpr auto move_tail(usize from, usize to) -> void
      {
        const usize tail = m_count - from;
        if (to < from)
          for (usize i = 0; i < tail; ++i)
            m_storage[to + i] = m_storage[from + i];
        else if (to > from)
          for (usize i = tail; i > 0; --i)
            m_storage[to + i - 1] = m_storage[from + i - 1];
      }

      std::span<MemoryRegion> AU_IN(memory) m_storage;
      usize m_count = 0;
    };

    // One in the middle of another splits it.
    static_assert([] {
      std::array<MemoryRegion, 3> r{};
      RegionList list(r);
      return list.paint(0x1000, 0x9000, EMemoryRegionType::Usable) &&
             list.paint(0x3800, 0x1000, EMemoryRegionType::XTLoader) && list.count() == 3 && r[0].base == 0x1000 &&
             r[0].size == 0x2000 && r[1].base == 0x3000 && r[1].size == 0x2000 &&
             r[1].type == EMemoryRegionType::XTLoader && r[2].base == 0x5000 && r[2].size == 0x5000 &&
             r[2].type == EMemoryRegionType::Usable;
    }());

    // One over several replaces them. Neighbours of the same type become one, but not across a gap.
    static_assert([] {
      std::array<MemoryRegion, 5> r{};
      RegionList list(r);
      const bool painted = list.paint(0x8000, 0x1000, EMemoryRegionType::Usable) &&
                           list.paint(0x1000, 0x1000, EMemoryRegionType::Usable) &&
                           list.paint(0x2000, 0x1000, EMemoryRegionType::Bad) &&
                           list.paint(0x3000, 0x1000, EMemoryRegionType::Usable) &&
                           list.paint(0x2000, 0x2000, EMemoryRegionType::Usable);
      list.merge();
      return painted && list.count() == 2 && r[0].base == 0x1000 && r[0].size == 0x3000 && r[1].base == 0x8000;
    }());

    // Free memory only has whole pages, and a list that is full says so.
    static_assert([] {
      std::array<MemoryRegion, 1> r{};
      RegionList list(r);
      return list.paint(0x1001, 0x1ffe, EMemoryRegionType::Usable) && list.count() == 0 &&
             list.paint(0x1001, 0x1ffe, EMemoryRegionType::Reserved) && r[0].size == 0x2000 &&
             !list.paint(0x8000, 0x1000, EMemoryRegionType::Usable) && list.count() == 1;
    }());
  } // namespace

  auto memory_region_capacity(const efi::MemoryMap &map, usize extra_count) -> usize
  {
    // One that lands inside of another splits it, which makes two more.
    return 2 * (map.max_count() + extra_count);
  }

  auto build_memory_regions(const efi::MemoryMap &map, std::span<const MemoryRegion> extra,
                            std::span<MemoryRegion> into) -> usize
  {
    RegionList regions(into);
    for (const EMemoryRegionType type : FIRMWARE_TYPES)
    {
      for (efi::Size i = 0; i < map.count(); ++i)
      {
        const auto descriptor = map.at(i);
        if (!descriptor || region_type(descriptor->type) != type)
          continue;
        const u64 max_pages = ~u64{0} >> efi::PAGE_SHIFT;
        const u64 pages = descriptor->number_of_pages > max_pages ? max_pages : descriptor->number_of_pages;
        if (!regions.paint(descriptor->physical_start, pages << efi::PAGE_SHIFT, type))
          return 0;
      }
    }
    for (const MemoryRegion &region : extra)
      if (!regions.paint(region.base, region.size, region.type))
        return 0;
    regions.merge();
    return regions.count();
  }

  auto to_string(EMemoryRegionType type) -> StringView AU_IN(static)
  {
    AU_EXAMPLE(to_string(EMemoryRegionType::Usable) == "Usable");

    switch (type)
    {
    case EMemoryRegionType::Usable:
      return "Usable";
    case EMemoryRegionType::BootReclaimable:
      return "BootReclaimable";
    case EMemoryRegionType::LoaderReclaimable:
      return "LoaderReclaimable";
    case EMemoryRegionType::XTLoader:
      return "XTLoader";
    case EMemoryRegionType::AcpiReclaimable:
      return "AcpiReclaimable";
    case EMemoryRegionType::AcpiNvs:
      return "AcpiNvs";
    case EMemoryRegionType::FirmwareRuntime:
      return "FirmwareRuntime";
    case EMemoryRegionType::Framebuffer:
      return "Framebuffer";
    case EMemoryRegionType::Persistent:
      return "Persistent";
    case EMemoryRegionType::Reserved:
      return "Reserved";
    case EMemoryRegionType::Bad:
      return "Bad";
    }
    return "Unknown";
  }
} // namespace nos::loader
