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

#include <auxid/macros.hpp>

namespace nos::xt::acpi
{
  namespace
  {
    AU_NEEDS_TRUSTED("data has length bytes")

    auto checksum_ok(const void *data, usize length) -> bool
    {
      u8 sum = 0;
      // SAFETY: the caller promises that there are length bytes.
      AU_UNSAFE
      {
        const auto *bytes = static_cast<const u8 *>(data);
        while (length-- != 0)
          sum = static_cast<u8>(sum + *bytes++);
      }
      return sum == 0;
    }

    // How many entries fit behind what comes before them. 0 if the length is damaged.
    constexpr auto count_entries(usize length, usize before, usize entry_size) -> usize
    {
      AU_EXAMPLE(count_entries(52, 36, 8) == 2);
      AU_EXAMPLE(count_entries(20, 36, 8) == 0);

      return length < before ? 0 : (length - before) / entry_size;
    }
  } // namespace

  auto Rsdp::has_xsdt() const -> bool
  {
    return revision >= 2 && xsdt_address != 0;
  }

  auto Rsdp::is_valid() const -> bool
  {
    // SAFETY: SIG_RSDP has all characters of the signature and a zero. The caller promises the bytes of the table.
    AU_UNSAFE
    {
      for (usize i = 0; i < sizeof(signature); i++)
        if (signature[i] != SIG_RSDP[i])
          return false;
      if (!checksum_ok(this, V1_LENGTH))
        return false;
      return revision < 2 || checksum_ok(this, length);
    }
  }

  auto SdtHeader::has_signature(const char (&sig)[5]) const -> bool
  {
    return signature[0] == sig[0] && signature[1] == sig[1] && signature[2] == sig[2] && signature[3] == sig[3];
  }

  auto SdtHeader::is_valid() const -> bool
  {
    // SAFETY: the caller promises the bytes of the table.
    AU_UNSAFE return checksum_ok(this, length);
  }

  auto Rsdt::entry_count() const -> usize
  {
    return count_entries(header.length, sizeof(SdtHeader), sizeof(u32));
  }

  auto Rsdt::entry(usize index) const -> u32
  {
    u32 value = 0;
    // SAFETY: the caller promises that the entry is in the table.
    AU_UNSAFE __builtin_memcpy(&value, reinterpret_cast<const u8 *>(entries) + index * sizeof(value), sizeof(value));
    return value;
  }

  auto Xsdt::entry_count() const -> usize
  {
    return count_entries(header.length, sizeof(SdtHeader), sizeof(u64));
  }

  auto Xsdt::entry(usize index) const -> u64
  {
    u64 value = 0;
    // SAFETY: the caller promises that the entry is in the table.
    AU_UNSAFE __builtin_memcpy(&value, reinterpret_cast<const u8 *>(entries) + index * sizeof(value), sizeof(value));
    return value;
  }

  auto Fadt::provides(usize field_end) const -> bool
  {
    return header.length >= field_end;
  }

  auto Fadt::dsdt_address() const -> u64
  {
    AU_ENSURES(address, address == dsdt || address == x_dsdt);

    if (provides(X_DSDT_OFFSET + sizeof(u64)) && x_dsdt != 0)
      return x_dsdt;
    return dsdt;
  }

  Madt::Iterator::Iterator(const u8 *AU_IN(table) at, const u8 *AU_IN(table) end) : m_at(at), m_end(end)
  {
  }

  auto Madt::Iterator::operator*() const -> const MadtEntryHeader &AU_IN(table)
  {
    if (m_at == m_end)
      __builtin_trap();
    // SAFETY: not at the end, so there is at least a header, as the constructor and operator++ make sure.
    AU_UNSAFE return *reinterpret_cast<const MadtEntryHeader *>(m_at);
  }

  auto Madt::Iterator::operator++() -> Iterator &
  {
    const u8 length = (**this).length;

    // SAFETY: goes to the next entry, but never behind the end of the table.
    AU_UNSAFE
    {
      const auto left = static_cast<usize>(m_end - m_at);
      m_at = length == 0 || left < length + sizeof(MadtEntryHeader) ? m_end : m_at + length;
    }
    return *this;
  }

  auto Madt::Iterator::operator!=(const Iterator &other) const -> bool
  {
    return m_at != other.m_at;
  }

  auto Madt::begin() const -> Iterator
  {
    // SAFETY: the caller promises that the table is whole.
    AU_UNSAFE return {entries, table_end()};
  }

  auto Madt::end() const -> Iterator
  {
    // SAFETY: the caller promises that the table is whole.
    AU_UNSAFE return {table_end(), table_end()};
  }

  auto Madt::table_end() const -> const u8 *
  {
    // SAFETY: the caller promises that the table has as many bytes as its header says.
    AU_UNSAFE return reinterpret_cast<const u8 *>(this) + header.length;
  }

  auto Mcfg::entry_count() const -> usize
  {
    return count_entries(header.length, sizeof(Mcfg), sizeof(McfgEntry));
  }

  auto find_table(u64 rsdp, const char (&signature)[5]) -> u64
  {
    // SAFETY: the caller promises the tables. Each one is only used after its checksum was right.
    AU_UNSAFE
    {
      const auto *const root = reinterpret_cast<const Rsdp *>(rsdp);
      if (root == nullptr || !root->is_valid())
        return 0;

      const bool has_xsdt = root->has_xsdt();
      const u64 list = has_xsdt ? root->xsdt_address : root->rsdt_address;
      const auto *const list_header = reinterpret_cast<const SdtHeader *>(list);
      if (list_header == nullptr || list_header->length < sizeof(SdtHeader) || !list_header->is_valid())
        return 0;

      const auto *const xsdt = reinterpret_cast<const Xsdt *>(list);
      const auto *const rsdt = reinterpret_cast<const Rsdt *>(list);
      const usize count = has_xsdt ? xsdt->entry_count() : rsdt->entry_count();
      for (usize i = 0; i < count; ++i)
      {
        const u64 address = has_xsdt ? xsdt->entry(i) : rsdt->entry(i);
        const auto *const table = reinterpret_cast<const SdtHeader *>(address);
        if (table != nullptr && table->has_signature(signature) && table->length >= sizeof(SdtHeader) &&
            table->is_valid())
          return address;
      }
    }
    return 0;
  }

  auto find_mcfg_entries(u64 rsdp) -> std::span<const McfgEntry> AU_IN(static)
  {
    // SAFETY: the caller promises the tables, and a table with this signature is an Mcfg.
    AU_UNSAFE
    {
      const u64 address = find_table(rsdp, SIG_MCFG);
      if (address == 0)
        return {};
      const auto &mcfg = *reinterpret_cast<const Mcfg *>(address);
      return {mcfg.entries, mcfg.entry_count()};
    }
  }

  auto find_pl011(u64 rsdp) -> u64
  {
    // SAFETY: the caller promises the tables, and a table with this signature is an Spcr.
    AU_UNSAFE
    {
      const u64 address = find_table(rsdp, SIG_SPCR);
      if (address == 0)
        return 0;
      const auto &spcr = *reinterpret_cast<const Spcr *>(address);
      if (spcr.header.length < sizeof(Spcr) || spcr.base_address.address_space_id != EAddressSpace::SystemMemory)
        return 0;
      const auto type = spcr.interface_type;
      const bool is_pl011 =
          type == ESerialInterface::Pl011 || type == ESerialInterface::Sbsa32Bit || type == ESerialInterface::Sbsa;
      return is_pl011 ? spcr.base_address.address : 0;
    }
  }
} // namespace nos::xt::acpi
