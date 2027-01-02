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

#include <acpi.hpp>
#include <address-space.hpp>
#include <aml.hpp>
#include <auxid/macros.hpp>
#include <base/print.hpp>
#include <base/xtloader.hpp>
#include <hal/cpu.hpp>
#include <hal/paging.hpp>
#include <hal/serial.hpp>
#include <hal/trap.hpp>
#include <memory-manager.hpp>
#include <platform.hpp>
#include <screen.hpp>
#include <xtloader.hpp>

#include <span>

namespace nos::xtloader
{
  using base::xtloader::EMemoryRegionType;
  using base::xtloader::MemoryRegion;
  using base::xtloader::XTLoadInfo;

  constexpr u64 TRAP_STACK_PAGE_COUNT = 4;

  // Must not allocate, as the heap may be what is broken.
  auto on_trap(const hal::trap::TrapInfo &info) -> void
  {
    base::write("\n[EXCEPTION]: ");
    base::write(info.name);
    base::write("\n    vector  ");
    base::write_hex(info.vector);
    base::write("\n    code    ");
    base::write_hex(info.code);
    base::write("\n    pc      ");
    base::write_hex(info.pc);
    base::write("\n    sp      ");
    base::write_hex(info.sp);
    base::write("\n    address ");
    base::write_hex(info.address);
    base::write("\n");
  }

  auto memory_regions(const XTLoadInfo &load_info) -> std::span<const MemoryRegion> AU_IN(static)
  {
    // SAFETY: the loader passes an array with this many regions. It is in memory of the loader, which is not reused.
    AU_UNSAFE return {reinterpret_cast<const MemoryRegion *>(load_info.memory_regions.base),
                      load_info.memory_regions.count};
  }

  // Runs in the address space and on the stack of the XT loader. Nothing of the firmware is in use any more.
  auto run(void *argument) -> void
  {
    // SAFETY: set_up() passes it. It is on the stack of the firmware, which is about to be reused, so it is copied.
    AU_UNSAFE const XTLoadInfo load_info = *static_cast<const XTLoadInfo *>(argument);

    // SAFETY: the firmware's stack, page tables and tables for exceptions have all been replaced, and the rest ended
    // with its boot services. map_memory() has mapped it.
    AU_UNSAFE platform::memory().add_regions(memory_regions(load_info), EMemoryRegionType::BootReclaimable);

    for (const MemoryRegion &region : memory_regions(load_info))
      if (region.type == EMemoryRegionType::XTLoader)
        base::println("[XTLOADER]: running at {:#x}", region.base); // To find the function of an exception.
    base::println("[XTLOADER]: {} MiB of memory are free",
                  platform::memory().free_page_count() * hal::PAGE_SIZE / (1024 * 1024));

    fill_screen(load_info.framebuffer, {});

    // SAFETY: the loader passes the RSDP of the firmware. Its tables are mapped for good, and this only runs once.
    AU_UNSAFE
    {
      if (xt::acpi::start_aml(load_info.acpi_rsdp, platform::map_registers).is_err())
      {
        base::println("[XTLOADER]: could not start ACPI");
        hal::cpu::halt();
      }
    }
    base::println("[XTLOADER]: ACPI knows {} devices", xt::acpi::device_count());

    // SAFETY: as above.
    AU_UNSAFE const auto mcfg_entries = xt::acpi::find_mcfg_entries(load_info.acpi_rsdp);

    // boot_check.sh waits for this line.
    base::println("[XTLOADER]: bootstrap successful.");

    on_startup(mcfg_entries);

    hal::cpu::halt();
  }

  // Only returns if it fails.
  auto set_up(XTLoadInfo &load_info) -> ResultT<void, hal::EMapError>
  {
    const auto regions = memory_regions(load_info);
    const auto &screen = load_info.framebuffer;

    auto &memory = platform::memory();
    // SAFETY: this memory is free, and the firmware has mapped it where it is. map_memory() does the same.
    AU_UNSAFE memory.add_regions(regions, EMemoryRegionType::Usable);
    platform::install();

    // SAFETY: the loader passes what the firmware said, which has the tables mapped. It does not use the port any more.
    AU_UNSAFE const auto console = hal::SerialPort::open(xt::acpi::find_pl011(load_info.acpi_rsdp));
    platform::set_console(console);

    // First, so that a mistake in the rest is seen.
    const auto trap_stack = memory.allocate_pages(TRAP_STACK_PAGE_COUNT);
    if (!trap_stack)
      return fail(hal::EMapError::NoMemory);
    // SAFETY: the stack was just allocated. It is mapped at its physical address, now and by map_memory().
    AU_UNSAFE
    {
      hal::trap::install(on_trap, *trap_stack + TRAP_STACK_PAGE_COUNT * hal::PAGE_SIZE);
    }

    AU_TRY_VAR(tables, hal::PageTables::create(memory));
    AU_TRY_DISCARD(map_memory(tables, memory, regions));
    if (const u64 page = console.register_page(); page != 0)
      AU_TRY_DISCARD(tables.map(memory, page, page, hal::PAGE_SIZE, {.write = true, .cache = hal::ECache::Uncached}));
    const u64 stack_top = AU_TRY(map_stack(tables, memory));
    platform::set_page_tables(tables);

    // SAFETY: the screen is mapped. map_memory() maps this program where it is, and the stack was just allocated.
    AU_UNSAFE
    {
      hal::cpu::flush_data_cache(screen.base, u64{screen.stride} * screen.height * sizeof(u32));
      hal::cpu::enter(tables, stack_top, run, &load_info);
    }
  }
} // namespace nos::xtloader

extern "C" void xt_loader_main(nos::base::xtloader::XTLoadInfo &load_info)
{
  nos::hal::cpu::disable_interrupts();
  if (nos::xtloader::set_up(load_info).is_err())
  {
    nos::base::write("[XTLOADER]: could not set up the address space\n");
  }
  nos::hal::cpu::halt();
}
