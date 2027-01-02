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

#include <auxid/macros.hpp>
#include <report.hpp>

#include <array>

namespace nos::hal::trap
{
  namespace
  {
    // The vectors that the processor itself uses. Interrupts are off, so no others are needed.
    constexpr usize VECTOR_COUNT = 32;
    constexpr u64 STUB_SIZE = 16;

    constexpr u16 CODE_SELECTOR = 0x08;
    constexpr u16 TSS_SELECTOR = 0x18;

    constexpr u64 GDT_CODE = 0x00af9b000000ffff; // Ring 0, 64 bits, can be read.
    constexpr u64 GDT_DATA = 0x00cf93000000ffff; // Ring 0, can be written.

    constexpr u8 GATE_INTERRUPT = 0x8e; // Present, ring 0, keeps interrupts off.
    constexpr u8 TRAP_STACK_INDEX = 1;

    struct [[gnu::packed]] AU_TRUSTED("laid out by the processor, without alignment") Tss
    {
      u32 reserved0{};
      std::array<u64, 3> privilege_stacks{};
      u64 reserved1{};
      std::array<u64, 7> interrupt_stacks{};
      u64 reserved2{};
      u16 reserved3{};
      u16 io_map_offset{};
    };

    struct Gate
    {
      u16 offset_low{};
      u16 selector{};
      u8 stack_index{};
      u8 type{};
      u16 offset_middle{};
      u32 offset_high{};
      u32 reserved{};
    };

    struct [[gnu::packed]] AU_TRUSTED("laid out by the processor, without alignment") TablePointer
    {
      u16 limit{};
      u64 base{};
    };

    static_assert(sizeof(Tss) == 104);
    static_assert(sizeof(Gate) == 16);
    static_assert(sizeof(TablePointer) == 10);

    // What the stubs push, the last one first.
    struct Frame
    {
      u64 r15, r14, r13, r12, r11, r10, r9, r8, rdi, rsi, rbp, rbx, rdx, rcx, rax;
      u64 vector;
      u64 code;
      u64 rip, cs, rflags, rsp, ss;
    };

    static_assert(sizeof(Frame) == 176);

    // SAFETY: only install() and the processor use it, and only one processor runs.
    AU_UNSAFE constinit Tss g_tss{};
    // SAFETY: only install() and the processor use it, and only one processor runs.
    AU_UNSAFE alignas(16) constinit std::array<u64, 5> g_gdt{};
    // SAFETY: only install() and the processor use it, and only one processor runs.
    AU_UNSAFE alignas(16) constinit std::array<Gate, VECTOR_COUNT> g_idt{};

    constexpr auto vector_name(u64 vector) -> StringView AU_IN(static)
    {
      AU_EXAMPLE(vector_name(14) == "page fault");

      switch (vector)
      {
      case 0:
        return "division error";
      case 2:
        return "non-maskable interrupt";
      case 3:
        return "breakpoint";
      case 6:
        return "invalid instruction";
      case 8:
        return "double fault";
      case 12:
        return "stack fault";
      case 13:
        return "general protection fault";
      case 14:
        return "page fault";
      case 17:
        return "alignment fault";
      case 18:
        return "machine check";
      default:
        return "unknown exception";
      }
    }

    constexpr auto make_gate(u64 address) -> Gate
    {
      AU_EXAMPLE(make_gate(0x1122334455667788).offset_low == 0x7788);
      AU_EXAMPLE(make_gate(0x1122334455667788).offset_middle == 0x5566);
      AU_EXAMPLE(make_gate(0x1122334455667788).offset_high == 0x11223344);

      return {.offset_low = static_cast<u16>(address & 0xffff),
              .selector = CODE_SELECTOR,
              .stack_index = TRAP_STACK_INDEX,
              .type = GATE_INTERRUPT,
              .offset_middle = static_cast<u16>((address >> 16) & 0xffff),
              .offset_high = static_cast<u32>(address >> 32)};
    }

    // The first half of the descriptor. The second is the upper half of the address.
    constexpr auto tss_descriptor(u64 address) -> u64
    {
      AU_EXAMPLE(tss_descriptor(0x12345678) == 0x1200893456780067);

      constexpr u64 present_tss = u64{0x89} << 40;
      return (sizeof(Tss) - 1) | ((address & 0xffffff) << 16) | present_tss | (((address >> 24) & 0xff) << 56);
    }
  } // namespace

  extern "C"
  {
    AU_NEEDS_TRUSTED("only the stubs call it")

    // SAFETY: the stubs pass the frame that they have just pushed.
    AU_UNSAFE [[noreturn, gnu::used]] void nos_hal_trap(const Frame *frame)
    {
      u64 address = 0;
      __asm__ volatile("mov %%cr2, %0" : "=r"(address));
      constexpr u64 page_fault = 14;
      report({.name = vector_name(frame->vector),
              .vector = frame->vector,
              .code = frame->code,
              .pc = frame->rip,
              .sp = frame->rsp,
              .address = frame->vector == page_fault ? address : 0});
    }
  }

  AU_NEEDS_TRUSTED("only the processor calls it")

  // SAFETY: makes a Frame of what the processor pushed, and never returns. One stub of STUB_SIZE bytes for each vector.
  // The bits of the mask are the vectors with an error code. The others push a 0 instead. The processor aligns the
  // stack to 16 bytes, and the frame keeps that.
  AU_UNSAFE [[gnu::naked, gnu::noinline, gnu::aligned(16)]] static auto trap_stubs() -> void
  {
    __asm__(".set .Lvector, 0\n"
            ".rept 32\n"
            ".balign 16\n"
            ".if ((0x60227d00 >> .Lvector) & 1) == 0\n"
            "pushq $0\n"
            ".endif\n"
            "pushq $.Lvector\n"
            "jmp .Ltrap_common\n"
            ".set .Lvector, .Lvector + 1\n"
            ".endr\n"
            ".Ltrap_common:\n"
            "push %rax\n"
            "push %rcx\n"
            "push %rdx\n"
            "push %rbx\n"
            "push %rbp\n"
            "push %rsi\n"
            "push %rdi\n"
            "push %r8\n"
            "push %r9\n"
            "push %r10\n"
            "push %r11\n"
            "push %r12\n"
            "push %r13\n"
            "push %r14\n"
            "push %r15\n"
            "cld\n"
            "mov %rsp, %rcx\n"
            "sub $32, %rsp\n"
            "call nos_hal_trap\n"
            "ud2\n");
  }

  auto install(Handler handler, u64 stack_top) -> void
  {
    set_handler(handler);

    // SAFETY: interrupts are off and no other processor runs, so nobody uses the tables while they change. They stay
    // for as long as this program is there. The new selectors are for the same kind of segments as those of the
    // firmware.
    AU_UNSAFE
    {
      g_tss.interrupt_stacks[TRAP_STACK_INDEX - 1] = stack_top;
      g_tss.io_map_offset = sizeof(Tss);

      const auto tss = reinterpret_cast<u64>(&g_tss);
      g_gdt = {0, GDT_CODE, GDT_DATA, tss_descriptor(tss), tss >> 32};

      const auto stubs = reinterpret_cast<u64>(&trap_stubs);
      for (usize i = 0; i < VECTOR_COUNT; ++i)
        g_idt[i] = make_gate(stubs + i * STUB_SIZE);

      const TablePointer gdt{.limit = sizeof(g_gdt) - 1, .base = reinterpret_cast<u64>(&g_gdt)};
      const TablePointer idt{.limit = sizeof(g_idt) - 1, .base = reinterpret_cast<u64>(&g_idt)};

      u64 scratch = 0;
      __asm__ volatile("lgdt %[gdt]\n\t"
                       "pushq $0x08\n\t"
                       "leaq 1f(%%rip), %[scratch]\n\t"
                       "pushq %[scratch]\n\t"
                       "lretq\n"
                       "1:\n\t"
                       "movl $0x10, %k[scratch]\n\t"
                       "movl %k[scratch], %%ds\n\t"
                       "movl %k[scratch], %%es\n\t"
                       "movl %k[scratch], %%fs\n\t"
                       "movl %k[scratch], %%gs\n\t"
                       "movl %k[scratch], %%ss\n\t"
                       "lidt %[idt]\n\t"
                       "ltr %w[tss]"
                       : [scratch] "=&r"(scratch)
                       : [gdt] "m"(gdt), [idt] "m"(idt), [tss] "r"(TSS_SELECTOR)
                       : "memory");
    }
  }
} // namespace nos::hal::trap
