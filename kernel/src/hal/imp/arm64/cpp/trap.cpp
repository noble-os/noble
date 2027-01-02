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

#include <hal/trap.hpp>

#include <arch/vectors.hpp>
#include <auxid/macros.hpp>
#include <report.hpp>

#include <array>

namespace nos::hal::trap
{
  namespace
  {
    // What the vectors store.
    struct Frame
    {
      std::array<u64, 31> x;
      u64 sp;
      u64 elr;
      u64 spsr;
      u64 esr;
      u64 far;
      u64 vector;
      u64 reserved;
    };

    static_assert(sizeof(Frame) == 304);

    // The class is in the upper bits of ESR_EL1.
    constexpr auto class_name(u64 exception_class) -> StringView AU_IN(static)
    {
      AU_EXAMPLE(class_name(0x25) == "data abort");

      switch (exception_class)
      {
      case 0x00:
        return "invalid instruction";
      case 0x0e:
        return "illegal state";
      case 0x21:
        return "instruction abort";
      case 0x22:
        return "misaligned pc";
      case 0x25:
        return "data abort";
      case 0x26:
        return "misaligned sp";
      case 0x2f:
        return "SError";
      case 0x3c:
        return "breakpoint instruction";
      default:
        return "unknown exception";
      }
    }
  } // namespace

  extern "C"
  {
    // SAFETY: only install() sets it, before the vectors can read it.
    AU_UNSAFE [[gnu::used]] constinit u64 nos_hal_trap_stack = 0;
  }

  extern "C"
  {
    AU_NEEDS_TRUSTED("only the vectors call it")

    // SAFETY: the vectors pass the frame that they have just stored.
    AU_UNSAFE [[noreturn, gnu::used]] void nos_hal_trap(const Frame *frame)
    {
      // The classes of exceptions that set FAR_EL1: aborts of instructions and data, and a PC that is not aligned.
      const u64 exception_class = frame->esr >> 26;
      const bool has_address = exception_class == 0x20 || exception_class == 0x21 || exception_class == 0x22 ||
                               exception_class == 0x24 || exception_class == 0x25;
      report({.name = class_name(exception_class),
              .vector = frame->vector,
              .code = frame->esr,
              .pc = frame->elr,
              .sp = frame->sp,
              .address = has_address ? frame->far : 0});
    }
  }

  AU_NEEDS_TRUSTED("only the processor calls it")

  // SAFETY: stores a Frame on the stack for exceptions, and never returns. One vector each 128 bytes. The stack pointer
  // may be bad, so until it is replaced, registers that nothing else uses hold what has to be kept: TPIDR_EL1 has x0,
  // TPIDRRO_EL0 has x1, and SP_EL0 has the stack pointer.
  AU_UNSAFE [[gnu::naked, gnu::noinline, gnu::aligned(2048)]] static auto trap_vectors() -> void
  {
    __asm__(".set .Lvector, 0\n"
            ".rept 16\n"
            ".balign 128\n"
            "msr tpidr_el1, x0\n"
            "msr tpidrro_el0, x1\n"
            "mov x0, sp\n"
            "msr sp_el0, x0\n"
            "mov x0, #.Lvector\n"
            "b .Ltrap_common\n"
            ".set .Lvector, .Lvector + 1\n"
            ".endr\n"
            ".balign 128\n"
            ".Ltrap_common:\n"
            "adrp x1, nos_hal_trap_stack\n"
            "ldr x1, [x1, :lo12:nos_hal_trap_stack]\n"
            "sub x1, x1, #304\n"
            "mov sp, x1\n"
            "str x0, [sp, #288]\n"
            "mrs x0, tpidr_el1\n"
            "mrs x1, tpidrro_el0\n"
            "stp x0, x1, [sp, #0]\n"
            "stp x2, x3, [sp, #16]\n"
            "stp x4, x5, [sp, #32]\n"
            "stp x6, x7, [sp, #48]\n"
            "stp x8, x9, [sp, #64]\n"
            "stp x10, x11, [sp, #80]\n"
            "stp x12, x13, [sp, #96]\n"
            "stp x14, x15, [sp, #112]\n"
            "stp x16, x17, [sp, #128]\n"
            "stp x18, x19, [sp, #144]\n"
            "stp x20, x21, [sp, #160]\n"
            "stp x22, x23, [sp, #176]\n"
            "stp x24, x25, [sp, #192]\n"
            "stp x26, x27, [sp, #208]\n"
            "stp x28, x29, [sp, #224]\n"
            "mrs x0, sp_el0\n"
            "stp x30, x0, [sp, #240]\n"
            "mrs x0, elr_el1\n"
            "mrs x1, spsr_el1\n"
            "stp x0, x1, [sp, #256]\n"
            "mrs x0, esr_el1\n"
            "mrs x1, far_el1\n"
            "stp x0, x1, [sp, #272]\n"
            "mov x29, xzr\n"
            "mov x30, xzr\n"
            "mov x0, sp\n"
            "bl nos_hal_trap\n"
            "brk #0\n");
  }

  auto install(Handler handler, u64 stack_top) -> void
  {
    set_handler(handler);

    // SAFETY: the caller promises the stack. The vectors stay for as long as this program is there.
    AU_UNSAFE
    {
      nos_hal_trap_stack = stack_top;

      // Exceptions at EL2 go to the firmware until cpu::enter() leaves it, which also sets the vectors of EL1.
      u64 level = 0;
      __asm__ volatile("mrs %0, CurrentEL" : "=r"(level));
      if (level >> 2 == 1)
        __asm__ volatile("msr vbar_el1, %0\n\tisb" : : "r"(arch::vector_table()) : "memory");
    }
  }
} // namespace nos::hal::trap

namespace nos::hal::arch
{
  auto vector_table() -> au::u64
  {
    // SAFETY: only the number is used.
    AU_UNSAFE return reinterpret_cast<au::u64>(&trap::trap_vectors);
  }
} // namespace nos::hal::arch
