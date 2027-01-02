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

#include <address-space.hpp>

#include <auxid/macros.hpp>
#include <base/pe.hpp>

namespace nos::xtloader
{
  namespace
  {
    namespace pe = base::pe;
    using base::xtloader::EMemoryRegionType;
    using base::xtloader::MemoryRegion;

    constexpr u64 STACK_BASE = 0xfffff00000000000;
    constexpr u64 STACK_PAGE_COUNT = 16;

    constexpr auto round_up_to_page(u64 size) -> u64
    {
      AU_EXAMPLE(round_up_to_page(1) == 4096);
      AU_EXAMPLE(round_up_to_page(4096) == 4096);

      return (size + hal::PAGE_SIZE - 1) & ~(hal::PAGE_SIZE - 1);
    }

    // The sections of this program, each with the access that it asks for.
    auto map_image(hal::PageTables &tables, MemoryManager &memory, const MemoryRegion &region)
        -> ResultT<void, hal::EMapError>
    {
      // SAFETY: the region is the image of this program, as the loader put it there. Only its headers are read.
      AU_UNSAFE const std::span<const u8> image(reinterpret_cast<const u8 *>(region.base), region.size);

      const auto dos = pe::try_load<pe::DosHeader>(image, 0);
      if (!dos)
        return fail(hal::EMapError::BadAddress);
      const auto nt = pe::try_load<pe::NtHeaders64>(image, dos->nt_offset);
      if (!nt)
        return fail(hal::EMapError::BadAddress);

      AU_TRY_DISCARD(tables.map(memory, region.base, region.base, round_up_to_page(nt->optional.headers_size), {}));

      u64 offset = u64{dos->nt_offset} + pe::OPTIONAL_HEADER_OFFSET + nt->file.optional_header_size;
      for (u16 i = 0; i < nt->file.section_count; ++i)
      {
        const auto section = pe::try_load<pe::SectionHeader>(image, offset);
        if (!section)
          return fail(hal::EMapError::BadAddress);
        offset += sizeof(pe::SectionHeader);

        const bool write = (section->characteristics & pe::SECTION_WRITE) != 0;
        const hal::PageAccess access{.write = write,
                                     .execute = !write && (section->characteristics & pe::SECTION_EXECUTE) != 0};
        const u64 address = region.base + section->virtual_address;
        AU_TRY_DISCARD(tables.map(memory, address, address, round_up_to_page(section->virtual_size), access));
      }
      return {};
    }

    auto map_region(hal::PageTables &tables, MemoryManager &memory, const MemoryRegion &region)
        -> ResultT<void, hal::EMapError>
    {
      switch (region.type)
      {
      case EMemoryRegionType::Usable:
      case EMemoryRegionType::BootReclaimable:
      case EMemoryRegionType::LoaderReclaimable:
      case EMemoryRegionType::AcpiReclaimable:
      case EMemoryRegionType::AcpiNvs:
      case EMemoryRegionType::FirmwareRuntime:
      case EMemoryRegionType::Persistent: {
        const u64 skipped = region.base == 0 ? hal::PAGE_SIZE : 0;
        const u64 base = region.base + skipped;
        return tables.map(memory, base, base, region.size - skipped, {.write = true});
      }
      case EMemoryRegionType::XTLoader:
        return map_image(tables, memory, region);
      case EMemoryRegionType::Framebuffer:
        return tables.map(memory, region.base, region.base, region.size,
                          {.write = true, .cache = hal::ECache::WriteCombining});
      case EMemoryRegionType::Reserved:
      case EMemoryRegionType::Bad:
        return {};
      }
      return {};
    }
  } // namespace

  auto map_memory(hal::PageTables &tables, MemoryManager &memory, std::span<const MemoryRegion> regions)
      -> ResultT<void, hal::EMapError>
  {
    for (const MemoryRegion &region : regions)
      AU_TRY_DISCARD(map_region(tables, memory, region));
    return {};
  }

  auto map_stack(hal::PageTables &tables, MemoryManager &memory) -> ResultT<u64, hal::EMapError>
  {
    const auto stack = memory.allocate_pages(STACK_PAGE_COUNT);
    if (!stack)
      return fail(hal::EMapError::NoMemory);
    constexpr u64 size = STACK_PAGE_COUNT * hal::PAGE_SIZE;
    AU_TRY_DISCARD(tables.map(memory, STACK_BASE, *stack, size, {.write = true}));
    return STACK_BASE + size;
  }
} // namespace nos::xtloader
