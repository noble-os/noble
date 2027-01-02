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

#include <auxid/macros.hpp>

namespace nos::base
{

  using namespace au;

  inline constexpr char SIG_RSDP[] = "RSD PTR ";
  inline constexpr char SIG_RSDT[] = "RSDT";
  inline constexpr char SIG_XSDT[] = "XSDT";
  inline constexpr char SIG_FADT[] = "FACP";
  inline constexpr char SIG_FACS[] = "FACS";
  inline constexpr char SIG_DSDT[] = "DSDT";
  inline constexpr char SIG_SSDT[] = "SSDT";
  inline constexpr char SIG_MADT[] = "APIC";
  inline constexpr char SIG_HPET[] = "HPET";
  inline constexpr char SIG_MCFG[] = "MCFG";
  inline constexpr char SIG_SRAT[] = "SRAT";
  inline constexpr char SIG_BGRT[] = "BGRT";
  inline constexpr char SIG_SPCR[] = "SPCR";

  AU_NEEDS_TRUSTED("data has length bytes")

  inline auto checksum_ok(const void *data, usize length) -> bool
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

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") Rsdp
  {
    char signature[8];
    u8 checksum;
    char oem_id[6];
    u8 revision;
    u32 rsdt_address;

    u32 length;
    u64 xsdt_address;
    u8 extended_checksum;
    u8 reserved[3];

    static constexpr usize V1_LENGTH = 20;

    auto has_xsdt() const -> bool
    {
      return revision >= 2 && xsdt_address != 0;
    }

    AU_NEEDS_TRUSTED("the whole table is in memory, with all the bytes that its header says")

    auto is_valid() const -> bool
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
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") SdtHeader
  {
    char signature[4];
    u32 length;
    u8 revision;
    u8 checksum;
    char oem_id[6];
    char oem_table_id[8];
    u32 oem_revision;
    u32 creator_id;
    u32 creator_revision;

    auto has_signature(const char (&sig)[5]) const -> bool
    {
      return signature[0] == sig[0] && signature[1] == sig[1] && signature[2] == sig[2] && signature[3] == sig[3];
    }

    AU_NEEDS_TRUSTED("the whole table is in memory, with all the bytes that its header says")

    auto is_valid() const -> bool
    {
      // SAFETY: the caller promises the bytes of the table.
      AU_UNSAFE return checksum_ok(this, length);
    }
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") Rsdt
  {
    SdtHeader header;
    u32 entries[];

    [[nodiscard]] auto entry_count() const -> usize
    {
      return (header.length - sizeof(SdtHeader)) / sizeof(u32);
    }

    AU_NEEDS_TRUSTED(
        "index is below entry_count(), and the whole table is in memory, with all the bytes that its header says")

    [[nodiscard]] auto entry(usize index) const -> u32
    {
      u32 value = 0;
      // SAFETY: the caller promises that the entry is in the table.
      AU_UNSAFE __builtin_memcpy(&value, reinterpret_cast<const u8 *>(entries) + index * 4, sizeof(value));
      return value;
    }
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") Xsdt
  {
    SdtHeader header;
    u64 entries[];

    [[nodiscard]] auto entry_count() const -> usize
    {
      return (header.length - sizeof(SdtHeader)) / sizeof(u64);
    }

    AU_NEEDS_TRUSTED(
        "index is below entry_count(), and the whole table is in memory, with all the bytes that its header says")

    [[nodiscard]] auto entry(usize index) const -> u64
    {
      u64 value = 0;
      // SAFETY: the caller promises that the entry is in the table.
      AU_UNSAFE __builtin_memcpy(&value, reinterpret_cast<const u8 *>(entries) + index * 8, sizeof(value));
      return value;
    }
  };

  enum class EAddressSpace : u8
  {
    SystemMemory = 0,
    SystemIo = 1,
    PciConfig = 2,
  };

  enum class EAccessSize : u8
  {
    Undefined = 0,
    Byte = 1,
    Word = 2,
    Dword = 3,
    Qword = 4,
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") GenericAddress
  {
    EAddressSpace address_space_id;
    u8 register_bit_width;
    u8 register_bit_offset;
    EAccessSize access_size;
    u64 address;
  };

  inline constexpr u16 FADT_IAPC_LEGACY_DEVICES = 0x0001;
  inline constexpr u16 FADT_IAPC_8042 = 0x0002;
  inline constexpr u16 FADT_IAPC_NO_VGA = 0x0004;
  inline constexpr u16 FADT_IAPC_NO_MSI = 0x0008;
  inline constexpr u16 FADT_IAPC_NO_ASPM = 0x0010;
  inline constexpr u16 FADT_IAPC_NO_CMOS_RTC = 0x0020;

  inline constexpr u32 FADT_WBINVD = 1u << 0;
  inline constexpr u32 FADT_PWR_BUTTON = 1u << 4;
  inline constexpr u32 FADT_SLP_BUTTON = 1u << 5;
  inline constexpr u32 FADT_TMR_VAL_EXT = 1u << 8;
  inline constexpr u32 FADT_RESET_REG_SUP = 1u << 10;
  inline constexpr u32 FADT_HW_REDUCED_ACPI = 1u << 20;

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") Fadt
  {
    SdtHeader header;
    u32 firmware_ctrl;
    u32 dsdt;
    u8 reserved0;
    u8 preferred_pm_profile;
    u16 sci_int;
    u32 smi_cmd;
    u8 acpi_enable;
    u8 acpi_disable;
    u8 s4_bios_req;
    u8 pstate_cnt;
    u32 pm1a_evt_blk;
    u32 pm1b_evt_blk;
    u32 pm1a_cnt_blk;
    u32 pm1b_cnt_blk;
    u32 pm2_cnt_blk;
    u32 pm_tmr_blk;
    u32 gpe0_blk;
    u32 gpe1_blk;
    u8 pm1_evt_len;
    u8 pm1_cnt_len;
    u8 pm2_cnt_len;
    u8 pm_tmr_len;
    u8 gpe0_blk_len;
    u8 gpe1_blk_len;
    u8 gpe1_base;
    u8 cst_cnt;
    u16 p_lvl2_lat;
    u16 p_lvl3_lat;
    u16 flush_size;
    u16 flush_stride;
    u8 duty_offset;
    u8 duty_width;
    u8 day_alrm;
    u8 mon_alrm;
    u8 century;
    u16 iapc_boot_arch;
    u8 reserved1;
    u32 flags;
    GenericAddress reset_reg;
    u8 reset_value;
    u16 arm_boot_arch;
    u8 fadt_minor_version;

    u64 x_firmware_ctrl;
    u64 x_dsdt;
    GenericAddress x_pm1a_evt_blk;
    GenericAddress x_pm1b_evt_blk;
    GenericAddress x_pm1a_cnt_blk;
    GenericAddress x_pm1b_cnt_blk;
    GenericAddress x_pm2_cnt_blk;
    GenericAddress x_pm_tmr_blk;
    GenericAddress x_gpe0_blk;
    GenericAddress x_gpe1_blk;

    GenericAddress sleep_control_reg;
    GenericAddress sleep_status_reg;

    u64 hypervisor_vendor_id;

    static constexpr usize X_DSDT_OFFSET = 140;

    auto provides(usize field_end) const -> bool
    {
      return header.length >= field_end;
    }

    auto dsdt_address() const -> u64
    {
      if (provides(X_DSDT_OFFSET + sizeof(u64)) && x_dsdt != 0)
        return x_dsdt;
      return dsdt;
    }
  };

  inline constexpr u32 MADT_PCAT_COMPAT = 0x1;

  enum class EMadtEntryType : u8
  {
    LocalApic = 0,
    IoApic = 1,
    IntSrcOverride = 2,
    NmiSource = 3,
    LocalApicNmi = 4,
    LocalApicOverride = 5,
    LocalX2Apic = 9,
    LocalX2ApicNmi = 10,
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") MadtEntryHeader
  {
    EMadtEntryType type;
    u8 length;

    template<typename T>
    AU_NEEDS_TRUSTED("the whole entry is in memory, with all the bytes that its header says")
    auto as() const -> const T *
    {
      // SAFETY: the type says what the entry is, and the caller promises all of its bytes.
      AU_UNSAFE return type == T::TYPE ? reinterpret_cast<const T *>(this) : nullptr;
    }
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") Madt
  {
    SdtHeader header;
    u32 local_apic_address;
    u32 flags;
    u8 entries[];

    // Goes through the entries. One with a wrong length ends the walk.
    class AU_LIFETIME(table) Iterator
    {
  public:
      AU_NEEDS_TRUSTED("both are in the same table, and `at` is `end` or an entry before it")

      Iterator(const u8 *AU_IN(table) at, const u8 *AU_IN(table) end) : m_at(at), m_end(end)
      {
      }

      auto operator*() const -> const MadtEntryHeader &AU_IN(table)
      {
        if (m_at == m_end)
          __builtin_trap();
        // SAFETY: not at the end, so there is at least a header, as the constructor and operator++ make sure.
        AU_UNSAFE return *reinterpret_cast<const MadtEntryHeader *>(m_at);
      }

      auto operator++() -> Iterator &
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

      auto operator!=(const Iterator &other) const -> bool
      {
        return m_at != other.m_at;
      }

  private:
      const u8 *AU_IN(table) m_at;
      const u8 *AU_IN(table) m_end;
    };

    AU_NEEDS_TRUSTED("the whole table is in memory, with all the bytes that its header says")

    auto begin() const -> Iterator
    {
      // SAFETY: the caller promises that the table is whole.
      AU_UNSAFE return {entries, table_end()};
    }

    AU_NEEDS_TRUSTED("the whole table is in memory, with all the bytes that its header says")

    auto end() const -> Iterator
    {
      // SAFETY: the caller promises that the table is whole.
      AU_UNSAFE return {table_end(), table_end()};
    }

private:
    AU_NEEDS_TRUSTED("the whole table is in memory, with all the bytes that its header says")

    auto table_end() const -> const u8 *
    {
      // SAFETY: the caller promises that the table has as many bytes as its header says.
      AU_UNSAFE return reinterpret_cast<const u8 *>(this) + header.length;
    }
  };

  inline constexpr u32 MADT_LAPIC_ENABLED = 0x1;
  inline constexpr u32 MADT_LAPIC_ONLINE_CAPABLE = 0x2;

  inline constexpr u16 MADT_POLARITY_MASK = 0x3;
  inline constexpr u16 MADT_POLARITY_CONFORMS = 0x0;
  inline constexpr u16 MADT_POLARITY_ACTIVE_HIGH = 0x1;
  inline constexpr u16 MADT_POLARITY_ACTIVE_LOW = 0x3;
  inline constexpr u16 MADT_TRIGGER_MASK = 0xc;
  inline constexpr u16 MADT_TRIGGER_CONFORMS = 0x0;
  inline constexpr u16 MADT_TRIGGER_EDGE = 0x4;
  inline constexpr u16 MADT_TRIGGER_LEVEL = 0xc;

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") MadtLocalApic
  {
    static constexpr EMadtEntryType TYPE = EMadtEntryType::LocalApic;

    MadtEntryHeader header;
    u8 acpi_processor_uid;
    u8 apic_id;
    u32 flags;
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") MadtIoApic
  {
    static constexpr EMadtEntryType TYPE = EMadtEntryType::IoApic;

    MadtEntryHeader header;
    u8 io_apic_id;
    u8 reserved;
    u32 io_apic_address;
    u32 global_system_interrupt_base;
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") MadtIntSrcOverride
  {
    static constexpr EMadtEntryType TYPE = EMadtEntryType::IntSrcOverride;

    MadtEntryHeader header;
    u8 bus;
    u8 source;
    u32 global_system_interrupt;
    u16 flags;
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") MadtNmiSource
  {
    static constexpr EMadtEntryType TYPE = EMadtEntryType::NmiSource;

    MadtEntryHeader header;
    u16 flags;
    u32 global_system_interrupt;
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") MadtLocalApicNmi
  {
    static constexpr EMadtEntryType TYPE = EMadtEntryType::LocalApicNmi;

    MadtEntryHeader header;
    u8 acpi_processor_uid;
    u16 flags;
    u8 local_apic_lint;
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") MadtLocalApicOverride
  {
    static constexpr EMadtEntryType TYPE = EMadtEntryType::LocalApicOverride;

    MadtEntryHeader header;
    u16 reserved;
    u64 local_apic_address;
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") MadtLocalX2Apic
  {
    static constexpr EMadtEntryType TYPE = EMadtEntryType::LocalX2Apic;

    MadtEntryHeader header;
    u16 reserved;
    u32 x2apic_id;
    u32 flags;
    u32 acpi_processor_uid;
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") MadtLocalX2ApicNmi
  {
    static constexpr EMadtEntryType TYPE = EMadtEntryType::LocalX2ApicNmi;

    MadtEntryHeader header;
    u16 flags;
    u32 acpi_processor_uid;
    u8 local_x2apic_lint;
    u8 reserved[3];
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") Hpet
  {
    SdtHeader header;
    u32 event_timer_block_id;
    GenericAddress base_address;
    u8 hpet_number;
    u16 minimum_clock_tick;
    u8 page_protection;
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") McfgEntry
  {
    u64 base_address;
    u16 pci_segment_group;
    u8 start_bus;
    u8 end_bus;
    u32 reserved;
  };

  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") Mcfg
  {
    SdtHeader header;
    u8 reserved[8];
    McfgEntry entries[];

    auto entry_count() const -> usize
    {
      return (header.length - sizeof(SdtHeader) - sizeof(reserved)) / sizeof(McfgEntry);
    }
  };

  static_assert(sizeof(Rsdp) == 36);
  static_assert(sizeof(SdtHeader) == 36);
  static_assert(sizeof(GenericAddress) == 12);
  static_assert(sizeof(Fadt) == 276);
  static_assert(__builtin_offsetof(Fadt, x_dsdt) == Fadt::X_DSDT_OFFSET);
  static_assert(sizeof(Madt) == 44);
  static_assert(sizeof(Hpet) == 56);
  static_assert(sizeof(McfgEntry) == 16);
  static_assert(sizeof(Mcfg) == 44);

  enum class ESerialInterface : u8
  {
    Pl011 = 0x03,
    Sbsa32Bit = 0x0d, // As a PL011, without the registers that set it up.
    Sbsa = 0x0e,
  };

  // The serial port that the firmware uses as its console. Only the first fields.
  struct [[gnu::packed]] AU_TRUSTED("laid out by the ACPI specification, without alignment") Spcr
  {
    SdtHeader header;
    ESerialInterface interface_type;
    u8 reserved[3];
    GenericAddress base_address;
  };

  static_assert(sizeof(Spcr) == 52);

  AU_NEEDS_TRUSTED("rsdp is 0 or the address of the RSDP of the firmware, and its tables are mapped where they are")

  // The address of the first table with this signature that is not damaged. 0 if there is none.
  inline auto find_acpi_table(u64 rsdp, const char (&signature)[5]) -> u64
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
} // namespace nos::base
