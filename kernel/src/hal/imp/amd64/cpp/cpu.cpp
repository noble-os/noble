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

#include <hal/cpu.hpp>

#include <arch/paging.hpp>
#include <auxid/macros.hpp>
#include <hal/port.hpp>

namespace nos::hal::cpu
{
  namespace
  {
    constexpr u32 MSR_PAT = 0x277;
    constexpr u32 MSR_EFER = 0xc0000080;
    constexpr u64 EFER_NO_EXECUTE = u64{1} << 11;

    constexpr u64 CR0_WRITE_PROTECT = u64{1} << 16;

    constexpr u64 CR4_GLOBAL_PAGES = u64{1} << 7;
    constexpr u64 CR4_PCID = u64{1} << 17;
    constexpr u64 CR4_CET = u64{1} << 23;

    constexpr u64 MIN_FREQUENCY = 100000000;
    constexpr u64 MAX_FREQUENCY = 10000000000;

    // The timer that every PC has (PIT). Its channel 2 is the one of the speaker.
    constexpr u16 TIMER_CHANNEL_2 = 0x42;
    constexpr u16 TIMER_COMMAND = 0x43;
    constexpr u16 TIMER_CONTROL = 0x61;
    constexpr u8 TIMER_COUNT_DOWN_ONCE = 0xb0; // Channel 2, first the low byte and then the high one.
    constexpr u8 CONTROL_RUN = 0x01;
    constexpr u8 CONTROL_SPEAKER = 0x02;
    constexpr u8 CONTROL_DONE = 0x20;
    constexpr u64 TIMER_FREQUENCY = 1193182;
    constexpr u16 TIMER_TICKS = 11932; // 10 ms
    constexpr u32 TIMER_MAX_READS = 1000000;

    // From the processor itself. 0 if it does not say it.
    auto reported_frequency() -> u64
    {
      constexpr u32 leaf = 0x15;
      u32 a = 0;
      u32 b = 0;
      u32 c = 0;
      u32 d = 0;
      // SAFETY: only reads what the processor says about itself.
      AU_UNSAFE
      {
        __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(0), "c"(0));
        if (a < leaf)
          return 0;
        __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(leaf), "c"(0));
      }
      return a == 0 ? 0 : u64{c} * b / a;
    }

    auto measured_frequency() -> u64
    {
      // SAFETY: nobody else uses this timer, and the speaker stays off.
      AU_UNSAFE
      {
        const auto control = static_cast<u8>(port::read<u8>(TIMER_CONTROL) & ~(CONTROL_RUN | CONTROL_SPEAKER));
        port::write<u8>(TIMER_CONTROL, control | CONTROL_RUN);
        port::write<u8>(TIMER_COMMAND, TIMER_COUNT_DOWN_ONCE);
        port::write<u8>(TIMER_CHANNEL_2, TIMER_TICKS & 0xff);
        port::write<u8>(TIMER_CHANNEL_2, TIMER_TICKS >> 8);

        const u64 start = cycle_count();
        u32 reads = 0;
        while (reads < TIMER_MAX_READS && (port::read<u8>(TIMER_CONTROL) & CONTROL_DONE) == 0)
          ++reads;
        const u64 cycles = cycle_count() - start;
        port::write<u8>(TIMER_CONTROL, control);
        return reads == TIMER_MAX_READS ? 0 : cycles * TIMER_FREQUENCY / TIMER_TICKS;
      }
    }

    AU_NEEDS_TRUSTED("the processor has this register")

    auto read_msr(u32 msr) -> u64
    {
      u32 low = 0;
      u32 high = 0;
      // SAFETY: the caller promises that it is there, and reading changes nothing.
      AU_UNSAFE
      {
        __asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
      }
      return (u64{high} << 32) | low;
    }

    AU_NEEDS_TRUSTED("the processor has this register, and everything still works with the value")

    auto write_msr(u32 msr, u64 value) -> void
    {
      // SAFETY: the caller promises it.
      AU_UNSAFE
      {
        __asm__ volatile("wrmsr"
                         :
                         : "c"(msr), "a"(static_cast<u32>(value)), "d"(static_cast<u32>(value >> 32))
                         : "memory");
      }
    }

    // Makes new page tables work the same everywhere: pages can forbid to execute them, and to write to them also for
    // the kernel, write-combining can be chosen, and nothing of the firmware is left in the TLB.
    auto prepare_paging() -> void
    {
      // SAFETY: the loader checked that the processor has all of this. The tables of the firmware work as before, as
      // they have no entry with PWT, and this code writes to nothing that they protect.
      AU_UNSAFE
      {
        write_msr(MSR_EFER, read_msr(MSR_EFER) | EFER_NO_EXECUTE);

        u64 cr4 = 0;
        __asm__ volatile("mov %%cr4, %0" : "=r"(cr4));
        cr4 &= ~(CR4_GLOBAL_PAGES | CR4_PCID | CR4_CET);
        __asm__ volatile("mov %0, %%cr4" : : "r"(cr4) : "memory");

        u64 cr0 = 0;
        __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
        __asm__ volatile("mov %0, %%cr0" : : "r"(cr0 | CR0_WRITE_PROTECT) : "memory");

        // No line may stay in the cache with a mode that its page does not have any more.
        __asm__ volatile("wbinvd" : : : "memory");
        write_msr(MSR_PAT, arch::PAT);
      }
    }

    AU_NEEDS_TRUSTED("only enter() calls it")

    // SAFETY: after the new tables are there, it only uses registers and the new stack. At the entry point, the stack
    // is as after a call: 32 bytes for the callee, and a return address, which is 0 and ends every walk over the stack.
    // rcx: the root, rdx: the stack, r8: the entry point, r9: its argument.
    AU_UNSAFE [[noreturn, gnu::naked, gnu::noinline]] auto switch_and_call(u64, u64, EntryPoint, void *) -> void
    {
      __asm__("mov %rcx, %cr3\n"
              "mov %rdx, %rsp\n"
              "mov %r9, %rcx\n"
              "xor %ebp, %ebp\n"
              "sub $32, %rsp\n"
              "push $0\n"
              "jmp *%r8\n");
    }
  } // namespace

  auto halt() -> void
  {
    while (true)
    {
      // SAFETY: nothing runs on this processor after this.
      AU_UNSAFE
      {
        __asm__ volatile("cli\n\thlt");
      }
    }
  }

  auto disable_interrupts() -> void
  {
    // SAFETY: only changes the interrupt flag.
    AU_UNSAFE
    {
      __asm__ volatile("cli" : : : "memory");
    }
  }

  auto cycle_count() -> u64
  {
    u32 low = 0;
    u32 high = 0;
    // SAFETY: only reads a counter.
    AU_UNSAFE
    {
      __asm__ volatile("rdtsc" : "=a"(low), "=d"(high));
    }
    return (u64{high} << 32) | low;
  }

  auto cycle_frequency() -> u64
  {
    const u64 reported = reported_frequency();
    const u64 frequency = reported != 0 ? reported : measured_frequency();
    return frequency < MIN_FREQUENCY || frequency > MAX_FREQUENCY ? MAX_FREQUENCY : frequency;
  }

  auto flush_data_cache(u64, u64) -> void
  {
    // enter() flushes all of it.
  }

  auto enter(const PageTables &tables, u64 stack_top, EntryPoint entry, void *argument) -> void
  {
    disable_interrupts();
    prepare_paging();
    // SAFETY: the caller promises that this code stays where it is, and that the stack is there.
    AU_UNSAFE switch_and_call(tables.roots()[0], stack_top, entry, argument);
  }
} // namespace nos::hal::cpu
