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

#include <efi/memory_map.hpp>

#include <auxid/macros.hpp>

namespace nos::loader::efi
{
  auto MemoryMap::read() -> EfiResult<MemoryMap>
  {
    // SAFETY: without a buffer, the firmware only writes the sizes. Each buffer has as many bytes as the map is told,
    // and the map owns it from the start.
    AU_UNSAFE
    {
      if (g_bs == nullptr)
        return fail(EStatus::Unsupported);

      // The map grows with this allocation and with later ones, and after the first try to exit, there is no bigger
      // buffer. So there is room for more descriptors, and more each time.
      for (Size spare = 32; spare <= 1024; spare *= 2)
      {
        Size size{}, key{}, descriptor_size{};
        u32 version{};
        const auto status = g_bs->get_memory_map(&size, nullptr, &key, &descriptor_size, &version);
        if (status != EStatus::BufferTooSmall)
          return fail(is_error(status) ? status : EStatus::DeviceError);

        const Size capacity = size + spare * descriptor_size;
        void *buffer{};
        AU_TRY_DISCARD(check(g_bs->allocate_pool(EMemoryType::LoaderData, capacity, &buffer)));
        if (buffer == nullptr)
          return fail(EStatus::OutOfResources);

        MemoryMap map(buffer, capacity);
        const auto read_status = map.refresh();
        if (read_status == EStatus::Success)
          return map;
        if (read_status != EStatus::BufferTooSmall)
          return fail(read_status);
      }
    }
    return fail(EStatus::BufferTooSmall);
  }

  MemoryMap::MemoryMap(MemoryMap &&other) noexcept
      : m_buffer(other.m_buffer), m_capacity(other.m_capacity), m_size(other.m_size), m_key(other.m_key),
        m_descriptor_size(other.m_descriptor_size), m_descriptor_version(other.m_descriptor_version)
  {
    other.m_buffer = nullptr;
    other.m_capacity = 0;
    other.m_size = 0;
  }

  MemoryMap::~MemoryMap()
  {
    // SAFETY: this is the only owner. Without the boot services, nothing can be freed.
    AU_UNSAFE if (m_buffer != nullptr && g_bs != nullptr) g_bs->free_pool(m_buffer);
  }

  auto MemoryMap::refresh() -> EStatus
  {
    // SAFETY: the buffer has m_capacity bytes, and the firmware writes no more than it is told.
    AU_UNSAFE
    {
      if (g_bs == nullptr || m_buffer == nullptr)
        return EStatus::Unsupported;

      m_size = 0;
      Size size = m_capacity;
      const auto status = g_bs->get_memory_map(&size, static_cast<MemoryDescriptor *>(m_buffer), &m_key,
                                               &m_descriptor_size, &m_descriptor_version);
      if (status != EStatus::Success)
        return status;
      if (m_descriptor_size < sizeof(MemoryDescriptor) || size > m_capacity)
        return EStatus::DeviceError;
      m_size = size;
      return EStatus::Success;
    }
  }

  auto MemoryMap::count() const -> Size
  {
    return m_descriptor_size == 0 ? 0 : m_size / m_descriptor_size;
  }

  auto MemoryMap::max_count() const -> Size
  {
    return m_descriptor_size == 0 ? 0 : m_capacity / m_descriptor_size;
  }

  auto MemoryMap::at(Size index) const -> Option<MemoryDescriptor>
  {
    if (index >= count())
      return {};
    MemoryDescriptor descriptor{};
    // SAFETY: the descriptor is one of those that the firmware wrote, and has at least the size of ours.
    AU_UNSAFE __builtin_memcpy(&descriptor, static_cast<const u8 *>(m_buffer) + index * m_descriptor_size,
                               sizeof(descriptor));
    return descriptor;
  }

  auto MemoryMap::address() const -> PhysicalAddress
  {
    // SAFETY: only the number is used. The firmware maps memory where it is.
    AU_UNSAFE return reinterpret_cast<PhysicalAddress>(m_buffer);
  }

  auto exit_boot_services(MemoryMap &map) -> EfiResult<>
  {
    // SAFETY: g_bs is null once they are gone. The caller promises that nobody needs them any more.
    AU_UNSAFE
    {
      if (g_bs == nullptr)
        return fail(EStatus::Unsupported);

      // An event of the firmware can change the map after it was read. The key is wrong then, and the map is read
      // again. Nothing else may be called in between.
      for (u32 attempt = 0; attempt < 8; ++attempt)
      {
        AU_TRY_DISCARD(check(map.refresh()));
        const auto status = g_bs->exit_boot_services(g_ih, map.key());
        if (status == EStatus::Success)
        {
          g_bs = nullptr;
          return {};
        }
        if (status != EStatus::InvalidParameter)
          return fail(is_error(status) ? status : EStatus::DeviceError);
      }
    }
    return fail(EStatus::InvalidParameter);
  }
} // namespace nos::loader::efi
