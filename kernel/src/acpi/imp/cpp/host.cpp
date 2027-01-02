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

#include <host.hpp>

#include <acpi.hpp>
#include <auxid/freestanding.hpp>
#include <auxid/macros.hpp>
#include <base/print.hpp>
#include <hal/cpu.hpp>
#include <hal/port.hpp>

#include <uacpi/kernel_api.h>

// The functions that uACPI needs from a kernel. Only one processor runs, with interrupts off, so locks do nothing, and
// work that is meant for later is done at once.

namespace nos::xt::acpi
{
  namespace
  {
    constexpr usize HEAP_ALIGNMENT = 16;

    constexpr u64 NANOSECONDS = 1000000000;
    constexpr u16 WAIT_FOREVER = 0xffff;

    // The configuration space of a function of a PCI device.
    constexpr u64 PCI_SPACE_SIZE = 4096;
    constexpr u64 PCI_OLD_SPACE_SIZE = 256;

    // The old way to get there, for a PC without an MCFG table.
    constexpr u16 PCI_ADDRESS_PORT = 0xcf8;
    constexpr u16 PCI_DATA_PORT = 0xcfc;
    constexpr u64 PCI_ADDRESS_ENABLE = 0x80000000;

    struct Host
    {
      u64 rsdp{};
      MapMemory map_memory{};
      u64 frequency{1}; // Of hal::cpu::cycle_count().
      u64 start{};
    };

    // SAFETY: only set_host() changes it, before anything else uses it.
    AU_UNSAFE constinit Host g_host{};

    auto host() -> Host
    {
      // SAFETY: as above, and only a copy leaves.
      AU_UNSAFE return g_host;
    }

    // uACPI only passes handles back. None may be null.
    AU_TRUSTED("the pointer is only a number, and nobody uses what it points to")

    auto to_handle(u64 number) -> uacpi_handle AU_IN(static)
    {
      return reinterpret_cast<uacpi_handle>(number);
    }

    AU_TRUSTED("the pointer is only a number, and nobody uses what it points to")

    auto to_number(uacpi_handle handle) -> u64
    {
      return reinterpret_cast<u64>(handle);
    }

    constexpr uacpi_u64 ANY_HANDLE = 1;

    // Does not overflow for some hundred years.
    constexpr auto to_nanoseconds(u64 cycles, u64 frequency) -> u64
    {
      AU_EXAMPLE(to_nanoseconds(3000, 1000) == 3 * NANOSECONDS);
      AU_EXAMPLE(to_nanoseconds(1500, 1000) == 1500000000);

      return cycles / frequency * NANOSECONDS + cycles % frequency * NANOSECONDS / frequency;
    }

    auto map(u64 address, u64 size) -> bool
    {
      const MapMemory map_memory = host().map_memory;
      return map_memory != nullptr && map_memory(address, size);
    }

    auto now() -> u64
    {
      const Host host = acpi::host();
      return to_nanoseconds(hal::cpu::cycle_count() - host.start, host.frequency);
    }

    auto wait(u64 nanoseconds) -> void
    {
      const u64 start = now();
      while (now() - start < nanoseconds)
        ;
    }

    // Where the configuration space of this function is in memory. 0 if it is not.
    auto find_pci_space(const uacpi_pci_address &address) -> u64
    {
      // SAFETY: start_aml() got the RSDP with its tables, and a table with this signature is an Mcfg.
      AU_UNSAFE
      {
        const u64 table = find_table(host().rsdp, SIG_MCFG);
        if (table == 0)
          return 0;
        const auto &mcfg = *reinterpret_cast<const Mcfg *>(table);
        for (usize i = 0; i < mcfg.entry_count(); ++i)
        {
          const McfgEntry entry = mcfg.entry(i);
          if (entry.pci_segment_group == address.segment && entry.start_bus <= address.bus &&
              address.bus <= entry.end_bus)
            return entry.base_address +
                   ((u64{address.bus} << 20) | (u64{address.device} << 15) | (u64{address.function} << 12));
        }
      }
      return 0;
    }

    // A handle for a PCI device is the address of its space, or if this bit is set, what its address port needs.
    constexpr u64 PCI_USES_PORTS = 1;

    template<typename T>
    AU_NEEDS_TRUSTED("device is from uacpi_kernel_pci_device_open(), and value can be written")
    auto read_pci(uacpi_handle device, u64 offset, T *value) -> uacpi_status
    {
      // SAFETY: a handle is only a number.
      AU_UNSAFE const u64 space = to_number(device);
      const bool uses_ports = (space & PCI_USES_PORTS) != 0;
      if (offset % sizeof(T) != 0 || offset >= (uses_ports ? PCI_OLD_SPACE_SIZE : PCI_SPACE_SIZE))
        return UACPI_STATUS_INVALID_ARGUMENT;
      // SAFETY: the offset is inside of the space of the device, which is mapped or reached with the two ports.
      AU_UNSAFE
      {
        if (uses_ports)
        {
          hal::port::write<u32>(PCI_ADDRESS_PORT, static_cast<u32>((space & ~PCI_USES_PORTS) | (offset & ~u64{3})));
          *value = hal::port::read<T>(static_cast<u16>(PCI_DATA_PORT + (offset & 3)));
        }
        else
        {
          *value = *reinterpret_cast<const volatile T *>(space + offset);
        }
      }
      return UACPI_STATUS_OK;
    }

    template<typename T>
    AU_NEEDS_TRUSTED("device is from uacpi_kernel_pci_device_open(), and may get this value")
    auto write_pci(uacpi_handle device, u64 offset, T value) -> uacpi_status
    {
      // SAFETY: a handle is only a number.
      AU_UNSAFE const u64 space = to_number(device);
      const bool uses_ports = (space & PCI_USES_PORTS) != 0;
      if (offset % sizeof(T) != 0 || offset >= (uses_ports ? PCI_OLD_SPACE_SIZE : PCI_SPACE_SIZE))
        return UACPI_STATUS_INVALID_ARGUMENT;
      // SAFETY: as in read_pci(), and the caller promises the value.
      AU_UNSAFE
      {
        if (uses_ports)
        {
          hal::port::write<u32>(PCI_ADDRESS_PORT, static_cast<u32>((space & ~PCI_USES_PORTS) | (offset & ~u64{3})));
          hal::port::write<T>(static_cast<u16>(PCI_DATA_PORT + (offset & 3)), value);
        }
        else
        {
          *reinterpret_cast<volatile T *>(space + offset) = value;
        }
      }
      return UACPI_STATUS_OK;
    }
  } // namespace

  auto set_host(u64 rsdp, MapMemory map_memory) -> void
  {
    // SAFETY: nothing of uACPI runs yet.
    AU_UNSAFE g_host = {.rsdp = rsdp,
                        .map_memory = map_memory,
                        .frequency = hal::cpu::cycle_frequency(),
                        .start = hal::cpu::cycle_count()};
  }
} // namespace nos::xt::acpi

extern "C"
{
  using namespace nos;
  using namespace nos::xt::acpi;

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_get_rsdp(uacpi_phys_addr *address)
  {
    // SAFETY: uACPI passes where to put it.
    AU_UNSAFE *address = host().rsdp;
    return UACPI_STATUS_OK;
  }

  void *uacpi_kernel_map(uacpi_phys_addr address, uacpi_size size)
  {
    if (!map(address, size))
    {
      // SAFETY: only a number that stands for an error.
      AU_UNSAFE return UACPI_MAP_FAILED;
    }
    return to_handle(address);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  void uacpi_kernel_unmap(void *, uacpi_size)
  {
    // It stays, as something else can be in the same page.
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  void uacpi_kernel_log(uacpi_log_level, const uacpi_char *text)
  {
    base::write("[ACPI]: ");
    // SAFETY: uACPI passes a text that ends with a new line and a zero.
    AU_UNSAFE base::write_cstr(text);
  }

  void *uacpi_kernel_alloc(uacpi_size size)
  {
    // SAFETY: can always be called. Without memory, it gives null.
    AU_UNSAFE return auxid_heap_alloc(size, HEAP_ALIGNMENT);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  void uacpi_kernel_free(void *block)
  {
    // SAFETY: uACPI only frees what uacpi_kernel_alloc() gave, once. The heap of the kernel does not use the size.
    AU_UNSAFE auxid_heap_free(block, 0, HEAP_ALIGNMENT);
  }

  uacpi_u64 uacpi_kernel_get_nanoseconds_since_boot()
  {
    return now();
  }

  void uacpi_kernel_stall(uacpi_u8 microseconds)
  {
    wait(u64{microseconds} * 1000);
  }

  void uacpi_kernel_sleep(uacpi_u64 milliseconds)
  {
    wait(milliseconds * 1000000);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_pci_device_open(uacpi_pci_address address, uacpi_handle *device)
  {
    u64 space = find_pci_space(address);
    if (space != 0)
    {
      if (!map(space, PCI_SPACE_SIZE))
        return UACPI_STATUS_MAPPING_FAILED;
    }
    else if (hal::port::EXIST && address.segment == 0)
    {
      space = PCI_ADDRESS_ENABLE | (u64{address.bus} << 16) | (u64{address.device} << 11) |
              (u64{address.function} << 8) | PCI_USES_PORTS;
    }
    else
    {
      return UACPI_STATUS_NOT_FOUND;
    }
    // SAFETY: uACPI passes where to put it.
    AU_UNSAFE *device = to_handle(space);
    return UACPI_STATUS_OK;
  }

  void uacpi_kernel_pci_device_close(uacpi_handle)
  {
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_io_map(uacpi_io_addr base, uacpi_size size, uacpi_handle *range)
  {
    constexpr u64 port_count = 0x10000;
    if (!hal::port::EXIST)
      return UACPI_STATUS_UNIMPLEMENTED;
    if (base >= port_count || size > port_count - base)
      return UACPI_STATUS_INVALID_ARGUMENT;
    // SAFETY: uACPI passes where to put it. Only the lower 16 bits are the port, so that it is never null.
    AU_UNSAFE *range = to_handle(port_count | base);
    return UACPI_STATUS_OK;
  }

  void uacpi_kernel_io_unmap(uacpi_handle)
  {
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_pci_read8(uacpi_handle device, uacpi_size offset, uacpi_u8 *value)
  {
    // SAFETY: uACPI passes a device from uacpi_kernel_pci_device_open(), and where to put the value.
    AU_UNSAFE return read_pci(device, offset, value);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_pci_write8(uacpi_handle device, uacpi_size offset, uacpi_u8 value)
  {
    // SAFETY: uACPI passes a device from uacpi_kernel_pci_device_open(). The firmware wants the value to be there.
    AU_UNSAFE return write_pci(device, offset, value);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_io_read8(uacpi_handle range, uacpi_size offset, uacpi_u8 *value)
  {
    // SAFETY: uACPI passes a range from uacpi_kernel_io_map(), and where to put the value.
    AU_UNSAFE *value = hal::port::read<u8>(static_cast<u16>(to_number(range) + offset));
    return UACPI_STATUS_OK;
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_io_write8(uacpi_handle range, uacpi_size offset, uacpi_u8 value)
  {
    // SAFETY: uACPI passes a range from uacpi_kernel_io_map(). The firmware wants the value to be there.
    AU_UNSAFE hal::port::write<u8>(static_cast<u16>(to_number(range) + offset), value);
    return UACPI_STATUS_OK;
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_pci_read16(uacpi_handle device, uacpi_size offset, uacpi_u16 *value)
  {
    // SAFETY: uACPI passes a device from uacpi_kernel_pci_device_open(), and where to put the value.
    AU_UNSAFE return read_pci(device, offset, value);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_pci_write16(uacpi_handle device, uacpi_size offset, uacpi_u16 value)
  {
    // SAFETY: uACPI passes a device from uacpi_kernel_pci_device_open(). The firmware wants the value to be there.
    AU_UNSAFE return write_pci(device, offset, value);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_io_read16(uacpi_handle range, uacpi_size offset, uacpi_u16 *value)
  {
    // SAFETY: uACPI passes a range from uacpi_kernel_io_map(), and where to put the value.
    AU_UNSAFE *value = hal::port::read<u16>(static_cast<u16>(to_number(range) + offset));
    return UACPI_STATUS_OK;
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_io_write16(uacpi_handle range, uacpi_size offset, uacpi_u16 value)
  {
    // SAFETY: uACPI passes a range from uacpi_kernel_io_map(). The firmware wants the value to be there.
    AU_UNSAFE hal::port::write<u16>(static_cast<u16>(to_number(range) + offset), value);
    return UACPI_STATUS_OK;
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_pci_read32(uacpi_handle device, uacpi_size offset, uacpi_u32 *value)
  {
    // SAFETY: uACPI passes a device from uacpi_kernel_pci_device_open(), and where to put the value.
    AU_UNSAFE return read_pci(device, offset, value);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_pci_write32(uacpi_handle device, uacpi_size offset, uacpi_u32 value)
  {
    // SAFETY: uACPI passes a device from uacpi_kernel_pci_device_open(). The firmware wants the value to be there.
    AU_UNSAFE return write_pci(device, offset, value);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_io_read32(uacpi_handle range, uacpi_size offset, uacpi_u32 *value)
  {
    // SAFETY: uACPI passes a range from uacpi_kernel_io_map(), and where to put the value.
    AU_UNSAFE *value = hal::port::read<u32>(static_cast<u16>(to_number(range) + offset));
    return UACPI_STATUS_OK;
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_io_write32(uacpi_handle range, uacpi_size offset, uacpi_u32 value)
  {
    // SAFETY: uACPI passes a range from uacpi_kernel_io_map(). The firmware wants the value to be there.
    AU_UNSAFE hal::port::write<u32>(static_cast<u16>(to_number(range) + offset), value);
    return UACPI_STATUS_OK;
  }

  // A semaphore is its number of units.
  uacpi_handle uacpi_kernel_create_semaphore(uacpi_u32 units)
  {
    void *const semaphore = uacpi_kernel_alloc(sizeof(u32));
    // SAFETY: the block was just allocated, with this size.
    AU_UNSAFE if (semaphore != nullptr) * static_cast<u32 *>(semaphore) = units;
    return semaphore;
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  void uacpi_kernel_free_semaphore(uacpi_handle semaphore)
  {
    // SAFETY: uACPI passes what uacpi_kernel_create_semaphore() gave.
    AU_UNSAFE uacpi_kernel_free(semaphore);
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_wait_for_semaphore(uacpi_handle semaphore, uacpi_u16 milliseconds)
  {
    // SAFETY: as above.
    AU_UNSAFE
    {
      auto &units = *static_cast<u32 *>(semaphore);
      if (units != 0)
      {
        --units;
        return UACPI_STATUS_OK;
      }
    }
    // Nobody else runs who could give one.
    if (milliseconds == WAIT_FOREVER)
      return UACPI_STATUS_INTERNAL_ERROR;
    uacpi_kernel_sleep(milliseconds);
    return UACPI_STATUS_TIMEOUT;
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  void uacpi_kernel_signal_semaphore(uacpi_handle semaphore)
  {
    // SAFETY: as above.
    AU_UNSAFE++ *static_cast<u32 *>(semaphore);
  }

  uacpi_thread_id uacpi_kernel_get_thread_id()
  {
    return to_handle(ANY_HANDLE);
  }

  uacpi_interrupt_state uacpi_kernel_disable_interrupts()
  {
    return 0;
  }

  void uacpi_kernel_restore_interrupts(uacpi_interrupt_state)
  {
  }

  uacpi_handle uacpi_kernel_create_spinlock()
  {
    return to_handle(ANY_HANDLE);
  }

  void uacpi_kernel_free_spinlock(uacpi_handle)
  {
  }

  uacpi_cpu_flags uacpi_kernel_lock_spinlock(uacpi_handle)
  {
    return 0;
  }

  void uacpi_kernel_unlock_spinlock(uacpi_handle, uacpi_cpu_flags)
  {
  }

  AU_TRUSTED("only uACPI calls it, with a request")

  uacpi_status uacpi_kernel_handle_firmware_request(uacpi_firmware_request *request)
  {
    if (request != nullptr && request->type == UACPI_FIRMWARE_REQUEST_TYPE_FATAL)
      base::write("[ACPI]: the firmware reports a fatal error\n");
    return UACPI_STATUS_OK;
  }

  // Interrupts are off, so the handler is never called.
  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  uacpi_status uacpi_kernel_install_interrupt_handler(uacpi_u32, uacpi_interrupt_handler, uacpi_handle,
                                                      uacpi_handle *handle)
  {
    // SAFETY: uACPI passes where to put it.
    AU_UNSAFE *handle = to_handle(ANY_HANDLE);
    return UACPI_STATUS_OK;
  }

  uacpi_status uacpi_kernel_uninstall_interrupt_handler(uacpi_interrupt_handler, uacpi_handle)
  {
    return UACPI_STATUS_OK;
  }

  uacpi_handle uacpi_kernel_create_work_item()
  {
    return to_handle(ANY_HANDLE);
  }

  void uacpi_kernel_free_work_item(uacpi_handle)
  {
  }

  AU_NEEDS_TRUSTED("only uACPI calls it, as its kernel_api.h says")

  void uacpi_kernel_schedule_work(uacpi_work_type, uacpi_handle, uacpi_work_handler handler, uacpi_handle argument)
  {
    // SAFETY: uACPI passes the argument that belongs to the handler, and allows to call it at once.
    AU_UNSAFE handler(argument);
  }

  uacpi_status uacpi_kernel_wait_for_work_completion()
  {
    return UACPI_STATUS_OK;
  }
}
