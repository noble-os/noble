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
#include <efi/efi.hpp>

namespace nos::loader::efi
{
  // The memory map of the firmware, in a buffer that is freed with this, unless the boot services have ended by then.
  // After that, the buffer stays for whoever runs next.
  class AU_TRUSTED("owns the buffer, and only reads the part of it that the firmware filled") MemoryMap final
  {
public:
    // Reads the map into a new buffer, which has room for the map to grow.
    [[nodiscard]] static auto read() -> EfiResult<MemoryMap>;

    MemoryMap(MemoryMap &&other) noexcept;
    ~MemoryMap();

    MemoryMap(const MemoryMap &) = delete;
    auto operator=(const MemoryMap &) -> MemoryMap & = delete;
    auto operator=(MemoryMap &&) -> MemoryMap & = delete;

    // Reads the map again, into the same buffer. Allocates nothing, so that the key stays valid.
    [[nodiscard]] auto refresh() -> EStatus;

    [[nodiscard]] auto count() const -> Size;

    // How many descriptors the buffer has room for, so refresh() never gives more.
    [[nodiscard]] auto max_count() const -> Size;

    // A copy of one descriptor. None if there are not that many.
    [[nodiscard]] auto at(Size index) const -> Option<MemoryDescriptor>;

    [[nodiscard]] auto address() const -> PhysicalAddress;

    // In bytes, of all descriptors together.
    [[nodiscard]] auto size() const -> Size
    {
      return m_size;
    }

    // How many bytes one descriptor is after the other. Can be more than sizeof(MemoryDescriptor).
    [[nodiscard]] auto descriptor_size() const -> Size
    {
      return m_descriptor_size;
    }

    [[nodiscard]] auto descriptor_version() const -> u32
    {
      return m_descriptor_version;
    }

    // What exit_boot_services() wants, to know that the map is still the current one.
    [[nodiscard]] auto key() const -> Size
    {
      return m_key;
    }

private:
    MemoryMap(void *buffer, Size capacity) : m_buffer(buffer), m_capacity(capacity)
    {
    }

    void *m_buffer = nullptr;
    Size m_capacity = 0;
    Size m_size = 0;
    Size m_key = 0;
    Size m_descriptor_size = 0;
    u32 m_descriptor_version = 0;
  };

  // Ends the boot services. `map` is the final memory map then. If this fails, the firmware may already have ended some
  // of them, so the caller can neither print nor return to the firmware.
  AU_NEEDS_TRUSTED("nobody uses anything of the boot services afterwards, such as a file or their memory")
  [[nodiscard]] auto exit_boot_services(MemoryMap &map) -> EfiResult<>;
} // namespace nos::loader::efi
