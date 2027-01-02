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
#include <arch/vectors.hpp>
#include <auxid/macros.hpp>

namespace nos::hal::cpu
{
  namespace
  {
    // TCR_EL1: 48 bits of address and pages of 4 KiB for both halves. The tables are in normal shared memory.
    constexpr u64 TCR_LOWER_HALF = (u64{16} << 0) | (u64{1} << 8) | (u64{1} << 10) | (u64{3} << 12);
    constexpr u64 TCR_UPPER_HALF = (u64{16} << 16) | (u64{1} << 24) | (u64{1} << 26) | (u64{3} << 28) | (u64{2} << 30);
    constexpr u32 TCR_PHYSICAL_SIZE_SHIFT = 32;
    constexpr u64 MAX_PHYSICAL_SIZE = 5; // 48 bits

    constexpr u64 SWITCH_CODE_SIZE = 1024;

    constexpr u64 MAX_FREQUENCY = 1000000000;

    auto translation_control() -> u64
    {
      u64 features = 0;
      // SAFETY: only reads a register.
      AU_UNSAFE
      {
        __asm__ volatile("mrs %0, id_aa64mmfr0_el1" : "=r"(features));
      }
      const u64 supported = features & 0xf;
      const u64 physical_size = supported > MAX_PHYSICAL_SIZE ? MAX_PHYSICAL_SIZE : supported;
      return TCR_LOWER_HALF | TCR_UPPER_HALF | (physical_size << TCR_PHYSICAL_SIZE_SHIFT);
    }

    AU_NEEDS_TRUSTED("only enter() calls it, which also wrote this code back to memory")

    // SAFETY: the MMU is off while the registers of the translation change, so until it is on again, this only uses
    // registers, and runs where it is, which is also its physical address.
    // x0 and x1: the roots, x2: TCR, x3: the stack, x4: the entry point, x5: its argument, x6: MAIR, x7: VBAR.
    AU_UNSAFE [[noreturn, gnu::naked, gnu::noinline, gnu::aligned(1024)]] auto switch_and_call(u64, u64, u64, u64,
                                                                                               EntryPoint, void *, u64,
                                                                                               u64) -> void
    {
      __asm__("msr daifset, #0xf\n"
              "dsb sy\n"
              "mrs x9, CurrentEL\n"
              "cmp x9, #(2 << 2)\n"
              "b.ne 2f\n"

              // EL2: turn off its MMU and caches, give everything to EL1, and go there.
              "mrs x9, sctlr_el2\n"
              "mov x10, #0x1005\n" // I, C, M
              "bic x9, x9, x10\n"
              "msr sctlr_el2, x9\n"
              "isb\n"
              "mov x9, #(1 << 31)\n" // EL1 has 64 bits.
              "msr hcr_el2, x9\n"
              "isb\n"
              "mrs x9, midr_el1\n"
              "msr vpidr_el2, x9\n"
              "mrs x9, mpidr_el1\n"
              "msr vmpidr_el2, x9\n"
              "mov x9, #3\n" // The timer and its counter.
              "msr cnthctl_el2, x9\n"
              "msr cntvoff_el2, xzr\n"
              "mov x9, #0x33ff\n" // Floating point.
              "msr cptr_el2, x9\n"
              "msr hstr_el2, xzr\n"
              "msr vttbr_el2, xzr\n"
              "mrs x9, id_aa64pfr0_el1\n"
              "ubfx x9, x9, #24, #4\n"
              "cbz x9, 1f\n"
              "mrs x9, S3_4_C12_C9_5\n" // ICC_SRE_EL2: the registers of the GICv3.
              "mov x10, #9\n"
              "orr x9, x9, x10\n"
              "msr S3_4_C12_C9_5, x9\n"
              "1:\n"
              "movz x9, #0x0800\n"
              "movk x9, #0x30d0, lsl #16\n"
              "msr sctlr_el1, x9\n"
              "mov x9, #0x3c5\n" // EL1 with its own stack pointer, all interrupts off.
              "msr spsr_el2, x9\n"
              "adr x9, 3f\n"
              "msr elr_el2, x9\n"
              "isb\n"
              "eret\n"

              // EL1: turn off its MMU and caches.
              "2:\n"
              "msr spsel, #1\n"
              "mrs x9, sctlr_el1\n"
              "mov x10, #0x1005\n"
              "bic x9, x9, x10\n"
              "msr sctlr_el1, x9\n"
              "isb\n"

              "3:\n"
              "mov x9, #(3 << 20)\n" // Floating point.
              "msr cpacr_el1, x9\n"
              "msr vbar_el1, x7\n"
              "msr mair_el1, x6\n"
              "msr tcr_el1, x2\n"
              "msr ttbr0_el1, x0\n"
              "msr ttbr1_el1, x1\n"
              "isb\n"
              "tlbi vmalle1\n"
              "ic iallu\n"
              "dsb sy\n"
              "isb\n"
              "movz x9, #0x181d\n" // I, C, M, checks the alignment of the stack, and the bits that have to be 1.
              "movk x9, #0x30d0, lsl #16\n"
              "msr sctlr_el1, x9\n"
              "isb\n"

              "mov sp, x3\n"
              "mov x29, xzr\n"
              "mov x30, xzr\n"
              "mov x0, x5\n"
              "br x4\n");
    }
  } // namespace

  auto halt() -> void
  {
    while (true)
    {
      // SAFETY: nothing runs on this processor after this.
      AU_UNSAFE
      {
        __asm__ volatile("msr daifset, #0xf\n\twfi");
      }
    }
  }

  auto disable_interrupts() -> void
  {
    // SAFETY: only changes the interrupt mask.
    AU_UNSAFE
    {
      __asm__ volatile("msr daifset, #0xf" : : : "memory");
    }
  }

  auto cycle_count() -> u64
  {
    u64 value = 0;
    // SAFETY: only reads a counter.
    AU_UNSAFE
    {
      __asm__ volatile("mrs %0, cntvct_el0" : "=r"(value));
    }
    return value;
  }

  auto cycle_frequency() -> u64
  {
    u64 value = 0;
    // SAFETY: only reads a register.
    AU_UNSAFE
    {
      __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(value));
    }
    return value == 0 ? MAX_FREQUENCY : value;
  }

  auto flush_data_cache(u64 address, u64 size) -> void
  {
    // SAFETY: the caller promises that the memory is mapped. What it contains stays the same.
    AU_UNSAFE
    {
      u64 cache_type = 0;
      __asm__ volatile("mrs %0, ctr_el0" : "=r"(cache_type));
      const u64 line = u64{4} << ((cache_type >> 16) & 0xf);
      for (u64 at = address & ~(line - 1); at < address + size; at += line)
        __asm__ volatile("dc civac, %0" : : "r"(at) : "memory");
      __asm__ volatile("dsb sy" : : : "memory");
    }
  }

  auto enter(const PageTables &tables, u64 stack_top, EntryPoint entry, void *argument) -> void
  {
    disable_interrupts();
    // SAFETY: the caller promises that this code stays where it is, and that the stack is there. Without the MMU, the
    // processor fetches the code from memory and not from the cache, so it is written back first.
    AU_UNSAFE
    {
      flush_data_cache(reinterpret_cast<u64>(&switch_and_call), SWITCH_CODE_SIZE);
      switch_and_call(tables.roots()[0], tables.roots()[1], translation_control(), stack_top, entry, argument,
                      arch::MAIR, arch::vector_table());
    }
  }
} // namespace nos::hal::cpu
