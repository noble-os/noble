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

#include <cpu-check.hpp>

#include <auxid/macros.hpp>

#if defined(LOADER_ARCH_ARM64) && LOADER_ARCH_ARM64
namespace nos::loader::arch
{
  namespace
  {
    struct Requirement
    {
      enum Reg : au::u8
      {
        Isar0,
        Mmfr1,
      };

      Reg reg;
      au::u8 shift;
      au::u8 min;
      StringView AU_IN(static) name;
    };

    constexpr Requirement REQUIREMENTS[] = {
        {Requirement::Isar0, 16, 1, "CRC32 (v8.1)"},
        {Requirement::Isar0, 20, 2, "LSE atomics (v8.1)"},
        {Requirement::Isar0, 28, 1, "RDM (v8.1)"},
        {Requirement::Mmfr1, 20, 1, "PAN (v8.1)"},
    };

    constexpr au::u64 MIN_EL = 1;
    constexpr au::u64 MAX_EL = 2;

    constexpr unsigned MMFR0_TGRAN4_SHIFT = 28;
    constexpr au::u64 MMFR0_TGRAN4_NONE = 0xf;

    auto field(au::u64 reg, unsigned shift) -> au::u64
    {
      return (reg >> shift) & 0xf;
    }

    auto current_el() -> au::u64
    {
      au::u64 value = 0;
      // SAFETY: only reads a register, which every privilege level that UEFI runs at may read.
      AU_UNSAFE
      {
        __asm__ volatile("mrs %0, CurrentEL" : "=r"(value));
      }
      return (value >> 2) & 3;
    }

    auto read(Requirement::Reg reg) -> au::u64
    {
      au::u64 value = 0;
      // SAFETY: only reads a register, which every privilege level that UEFI runs at may read.
      AU_UNSAFE
      {
        if (reg == Requirement::Isar0)
          __asm__ volatile("mrs %0, id_aa64isar0_el1" : "=r"(value));
        else
          __asm__ volatile("mrs %0, id_aa64mmfr1_el1" : "=r"(value));
      }
      return value;
    }

    auto read_mmfr0() -> au::u64
    {
      au::u64 value = 0;
      // SAFETY: only reads a register, which every privilege level that UEFI runs at may read.
      AU_UNSAFE
      {
        __asm__ volatile("mrs %0, id_aa64mmfr0_el1" : "=r"(value));
      }
      return value;
    }
  } // namespace

  constexpr StringView MINIMUM_CPU = "an ARMv8.2 CPU (Cortex-A76, Snapdragon 850)";

  auto check_cpu_state() -> au::ResultT<void, au::String>
  {
    const au::u64 el = current_el();
    if (el < MIN_EL || el > MAX_EL)
      return au::fail(au::String::format("The firmware runs at EL{}; the handoff needs EL1 or EL2.\n", el));
    if (field(read_mmfr0(), MMFR0_TGRAN4_SHIFT) == MMFR0_TGRAN4_NONE)
      return au::fail(au::String("This CPU does not support the 4 KiB translation granule.\n"));
    return {};
  }

  auto append_missing_features(au::String &out) -> void
  {
    for (const auto &r : REQUIREMENTS)
      if (field(read(r.reg), r.shift) < r.min)
        out += au::String::format("  {}\n", r.name);
  }
} // namespace nos::loader::arch

#elif defined(LOADER_ARCH_AMD64) && LOADER_ARCH_AMD64

#  include <cpuid.h>

namespace nos::loader::arch
{
  namespace
  {

    struct Requirement
    {
      enum Reg : au::u8
      {
        Ebx,
        Ecx,
        Edx,
      };

      au::u32 leaf;
      Reg reg;
      au::u8 bit;
      StringView AU_IN(static) name;
    };

    constexpr Requirement REQUIREMENTS[] = {
        {0x00000001, Requirement::Ecx, 0, "SSE3"},         {0x00000001, Requirement::Ecx, 9, "SSSE3"},
        {0x00000001, Requirement::Ecx, 12, "FMA"},         {0x00000001, Requirement::Ecx, 13, "CMPXCHG16B"},
        {0x00000001, Requirement::Ecx, 19, "SSE4.1"},      {0x00000001, Requirement::Ecx, 20, "SSE4.2"},
        {0x00000001, Requirement::Ecx, 22, "MOVBE"},       {0x00000001, Requirement::Ecx, 23, "POPCNT"},
        {0x00000001, Requirement::Ecx, 28, "AVX"},         {0x00000001, Requirement::Ecx, 29, "F16C"},
        {0x00000007, Requirement::Ebx, 3, "BMI1"},         {0x00000007, Requirement::Ebx, 5, "AVX2"},
        {0x00000007, Requirement::Ebx, 8, "BMI2"},         {0x80000001, Requirement::Ecx, 0, "LAHF/SAHF"},
        {0x80000001, Requirement::Ecx, 5, "LZCNT"},

        {0x00000001, Requirement::Ecx, 26, "XSAVE"},       {0x00000001, Requirement::Ecx, 30, "RDRAND"},
        {0x00000001, Requirement::Edx, 4, "TSC"},          {0x00000001, Requirement::Edx, 9, "APIC"},
        {0x00000001, Requirement::Edx, 16, "PAT"},         {0x00000007, Requirement::Ebx, 0, "FSGSBASE"},
        {0x00000007, Requirement::Ebx, 7, "SMEP"},         {0x00000007, Requirement::Ebx, 18, "RDSEED"},
        {0x00000007, Requirement::Ebx, 19, "ADX"},         {0x00000007, Requirement::Ebx, 20, "SMAP"},
        {0x00000007, Requirement::Ebx, 23, "CLFLUSHOPT"},  {0x80000001, Requirement::Edx, 20, "NX"},
        {0x80000001, Requirement::Edx, 26, "1 GiB pages"},
    };

    constexpr au::u64 CR4_LA57 = au::u64{1} << 12;

    auto has(const Requirement &r) -> bool
    {
      unsigned eax = 0, ebx = 0, ecx = 0, edx = 0;
      // SAFETY: only writes the four variables. It checks first that the leaf exists.
      AU_UNSAFE if (__get_cpuid_count(r.leaf, 0, &eax, &ebx, &ecx, &edx) == 0) return false;
      const unsigned value = r.reg == Requirement::Ebx ? ebx : r.reg == Requirement::Ecx ? ecx : edx;
      return (value >> r.bit & 1) != 0;
    }

    auto read_cr4() -> au::u64
    {
      au::u64 value = 0;
      // SAFETY: only reads a register, which every privilege level that UEFI runs at may read.
      AU_UNSAFE
      {
        __asm__ volatile("mov %%cr4, %0" : "=r"(value));
      }
      return value;
    }
  } // namespace

  constexpr StringView MINIMUM_CPU = "an AMD Zen or Intel 7th generation Core CPU";

  auto check_cpu_state() -> au::ResultT<void, au::String>
  {
    if ((read_cr4() & CR4_LA57) != 0)
      return au::fail(au::String("The firmware runs with 5-level paging, which the handoff does not support yet.\n"));
    return {};
  }

  auto append_missing_features(au::String &out) -> void
  {
    for (const auto &r : REQUIREMENTS)
      if (!has(r))
        out += au::String::format("  {}\n", r.name);
  }
} // namespace nos::loader::arch

#endif

namespace nos::loader
{
  auto check_cpu() -> ResultT<void, String>
  {
    if (auto state = arch::check_cpu_state(); state.is_err())
      return state;

    au::String missing;
    arch::append_missing_features(missing);
    if (missing.empty())
      return {};

    return au::fail(au::String::format("NobleOS needs {} or newer. This CPU lacks:\n{}", arch::MINIMUM_CPU, missing));
  }
} // namespace nos::loader