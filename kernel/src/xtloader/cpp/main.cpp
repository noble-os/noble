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
#include <base/xtloader.hpp>
#include <frame-allocator.hpp>
#include <hal/cpu.hpp>
#include <hal/paging.hpp>
#include <hal/trap.hpp>
#include <screen.hpp>

#include <span>

namespace nos::xtloader
{
  using base::xtloader::MemoryRegion;
  using base::xtloader::XTLoadInfo;

  constexpr Color GREEN{.blue = 0, .green = 200, .red = 10};
  constexpr Color SETUP_FAILED{.blue = 0, .green = 0, .red = 200};
  constexpr Color EXCEPTION{.blue = 200, .green = 0, .red = 0};

  constexpr u64 TRAP_STACK_PAGE_COUNT = 4;

  // What is still needed after the switch to the new stack.
  struct AU_LIFETIME(regions) State
  {
    XTLoadInfo::Framebuffer screen;
    FrameAllocator AU_IN(regions) frames; // Knows which pages are used, so it has to be the only one.
  };

  // SAFETY: only set_up() sets it, before on_trap() can be called.
  AU_UNSAFE constinit XTLoadInfo::Framebuffer g_trap_screen{};

  auto on_trap(const hal::trap::TrapInfo &) -> void
  {
    // SAFETY: nobody changes it any more.
    AU_UNSAFE fill_screen(g_trap_screen, EXCEPTION);
  }

  // Runs in the address space and on the stack of the XT loader. Nothing of the firmware is in use any more.
  auto run(void *argument) -> void
  {
    // SAFETY: set_up() passes its state. That is on the stack of the firmware, which is still mapped, but free from now
    // on, so it is copied.
    AU_UNSAFE State state = *static_cast<const State *>(argument);

    fill_rect(state.screen, 200, 200, 250, 100, GREEN);

    hal::cpu::halt();
  }

  // Only returns if it fails.
  auto set_up(const XTLoadInfo &load_info) -> ResultT<void, hal::EMapError>
  {
    // SAFETY: the loader passes an array with this many regions, which nobody changes.
    AU_UNSAFE const std::span<const MemoryRegion> regions(
        reinterpret_cast<const MemoryRegion *>(load_info.memory_regions.base), load_info.memory_regions.count);
    const auto &screen = load_info.framebuffer;
    State state{.screen = screen, .frames = FrameAllocator(regions)};

    // First, so that a mistake in the rest is seen.
    const auto trap_stack = state.frames.allocate(TRAP_STACK_PAGE_COUNT);
    if (!trap_stack)
      return fail(hal::EMapError::NoMemory);
    // SAFETY: the stack was just allocated. It is mapped at its physical address, now and by map_memory().
    AU_UNSAFE
    {
      g_trap_screen = screen;
      hal::trap::install(on_trap, *trap_stack + TRAP_STACK_PAGE_COUNT * hal::PAGE_SIZE);
    }

    AU_TRY_VAR(tables, hal::PageTables::create(state.frames));
    AU_TRY_DISCARD(map_memory(tables, state.frames, regions));
    const u64 stack_top = AU_TRY(map_stack(tables, state.frames));

    // SAFETY: the screen is mapped. map_memory() maps this program where it is, and the stack was just allocated.
    AU_UNSAFE
    {
      hal::cpu::flush_data_cache(screen.base, u64{screen.stride} * screen.height * sizeof(u32));
      hal::cpu::enter(tables, stack_top, run, &state);
    }
  }
} // namespace nos::xtloader

extern "C" void xt_loader_main(nos::base::xtloader::XTLoadInfo &load_info)
{
  nos::hal::cpu::disable_interrupts();
  if (nos::xtloader::set_up(load_info).is_err())
    nos::xtloader::fill_screen(load_info.framebuffer, nos::xtloader::SETUP_FAILED);
  nos::hal::cpu::halt();
}
