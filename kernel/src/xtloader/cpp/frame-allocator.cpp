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

#include <frame-allocator.hpp>

#include <auxid/macros.hpp>

#include <string.h>

namespace nos::xtloader
{
  auto FrameAllocator::allocate(u64 count) -> Option<u64>
  {
    using base::xtloader::EMemoryRegionType;

    for (; m_index < m_regions.size(); ++m_index)
    {
      const auto &region = m_regions[m_index];
      const u64 end = region.base + region.size;
      const u64 start = region.base > m_next ? region.base : m_next;
      if (region.type != EMemoryRegionType::Usable || start >= end || (end - start) / hal::PAGE_SIZE < count)
        continue;

      m_next = start + count * hal::PAGE_SIZE;
      // SAFETY: the firmware said that this memory is free, and nobody else gives it out. It is mapped where it is, by
      // the firmware at first, and then by map_memory().
      AU_UNSAFE memset(reinterpret_cast<void *>(start), 0, count * hal::PAGE_SIZE);
      return start;
    }
    return {};
  }
} // namespace nos::xtloader
