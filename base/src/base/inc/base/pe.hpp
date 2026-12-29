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

#pragma once

import auxid;

#include <auxid/bytes.hpp>
#include <auxid/macros.hpp>

#include <array>
#include <bit>
#include <concepts>
#include <optional>
#include <span>

namespace nos::base::pe
{
  inline constexpr au::u16 DOS_MAGIC = 0x5a4d;
  inline constexpr au::u32 NT_SIGNATURE = 0x00004550;
  inline constexpr au::u16 OPTIONAL_MAGIC_PE32_PLUS = 0x20b;

  inline constexpr au::u16 MACHINE_AMD64 = 0x8664;
  inline constexpr au::u16 MACHINE_ARM64 = 0xaa64;

  inline constexpr au::u16 FILE_RELOCATIONS_STRIPPED = 0x0001;

  inline constexpr au::u16 SUBSYSTEM_NATIVE = 1;

  inline constexpr au::u16 DLL_DYNAMIC_BASE = 0x0040;

  inline constexpr au::u32 DIRECTORY_BASE_RELOCATION = 5;
  inline constexpr au::u32 DIRECTORY_COUNT = 16;

  inline constexpr au::u32 SECTION_CODE = 0x00000020;
  inline constexpr au::u32 SECTION_INITIALIZED_DATA = 0x00000040;
  inline constexpr au::u32 SECTION_UNINITIALIZED_DATA = 0x00000080;
  inline constexpr au::u32 SECTION_DISCARDABLE = 0x02000000;
  inline constexpr au::u32 SECTION_EXECUTE = 0x20000000;
  inline constexpr au::u32 SECTION_READ = 0x40000000;
  inline constexpr au::u32 SECTION_WRITE = 0x80000000;

  inline constexpr au::u32 RELOCATION_ABSOLUTE = 0;
  inline constexpr au::u32 RELOCATION_DIR64 = 10;

  struct DosHeader
  {
    au::u16 magic;
    au::u8 unused[58];
    au::u32 nt_offset;
  };

  struct FileHeader
  {
    au::u16 machine;
    au::u16 section_count;
    au::u32 time_date_stamp;
    au::u32 symbol_table_offset;
    au::u32 symbol_count;
    au::u16 optional_header_size;
    au::u16 characteristics;
  };

  struct DataDirectory
  {
    au::u32 virtual_address;
    au::u32 size;
  };

  struct OptionalHeader64
  {
    au::u16 magic;
    au::u8 linker_major;
    au::u8 linker_minor;
    au::u32 code_size;
    au::u32 initialized_data_size;
    au::u32 uninitialized_data_size;
    au::u32 entry_point;
    au::u32 code_base;
    au::u64 image_base;
    au::u32 section_alignment;
    au::u32 file_alignment;
    au::u16 os_major, os_minor;
    au::u16 image_major, image_minor;
    au::u16 subsystem_major, subsystem_minor;
    au::u32 win32_version;
    au::u32 image_size;
    au::u32 headers_size;
    au::u32 checksum;
    au::u16 subsystem;
    au::u16 dll_characteristics;
    au::u64 stack_reserve, stack_commit;
    au::u64 heap_reserve, heap_commit;
    au::u32 loader_flags;
    au::u32 directory_count;
    DataDirectory directories[DIRECTORY_COUNT];
  };

  struct NtHeaders64
  {
    au::u32 signature;
    FileHeader file;
    OptionalHeader64 optional;
  };

  struct SectionHeader
  {
    char name[8];
    au::u32 virtual_size;
    au::u32 virtual_address;
    au::u32 raw_size;
    au::u32 raw_offset;
    au::u32 relocations_offset;
    au::u32 line_numbers_offset;
    au::u16 relocation_count;
    au::u16 line_number_count;
    au::u32 characteristics;
  };

  [[nodiscard]] constexpr auto is_loaded(const SectionHeader &section) -> bool
  {
    return (section.virtual_size | section.raw_size) != 0 && (section.characteristics & SECTION_DISCARDABLE) == 0;
  }

  struct RelocationBlock
  {
    au::u32 page_rva;
    au::u32 block_size;
  };

  static_assert(sizeof(DosHeader) == 64);
  static_assert(sizeof(FileHeader) == 20);
  static_assert(sizeof(OptionalHeader64) == 240);
  static_assert(sizeof(NtHeaders64) == 264);
  static_assert(sizeof(SectionHeader) == 40);
  static_assert(sizeof(RelocationBlock) == 8);

  // Where the optional header starts, from the start of the NT headers.
  inline constexpr au::usize OPTIONAL_HEADER_OFFSET = sizeof(NtHeaders64) - sizeof(OptionalHeader64);
  static_assert(OPTIONAL_HEADER_OFFSET == offsetof(NtHeaders64, optional));

  // The parts of a PE file that are only numbers, without padding, so every pattern of bytes is one.
  template<typename T>
  concept Header = std::same_as<T, DosHeader> || std::same_as<T, NtHeaders64> || std::same_as<T, SectionHeader> ||
                   std::same_as<T, RelocationBlock>;

  // A copy of the header at `at`, which needs no alignment. Empty if it is not all inside of `from`.
  template<Header T>
  [[nodiscard]] constexpr auto try_load(std::span<const au::u8> from, au::usize at) -> std::optional<T>
  {
    const auto raw = au::bytes::try_take<sizeof(T)>(from, at);
    if (!raw)
      return std::nullopt;
    std::array<au::u8, sizeof(T)> copy{};
    au::usize i = 0;
    for (const au::u8 byte : *raw)
    {
      copy[i] = byte;
      ++i;
    }
    // SAFETY: Header only accepts types that are nothing but numbers.
    AU_UNSAFE return std::bit_cast<T>(copy);
  }

} // namespace nos::base::pe
