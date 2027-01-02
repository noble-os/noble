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

#include <range-list.hpp>

#include <auxid/macros.hpp>

namespace nos::xtloader
{
  namespace
  {
    struct Range
    {
      u64 size{};
      u64 next{}; // The address of the next range. 0 if it is the last one.
    };

    static_assert(sizeof(Range) == 16);

    AU_NEEDS_TRUSTED("a free range starts there")

    auto read_range(u64 address) -> Range
    {
      // SAFETY: the caller promises that write_range() was there, and nobody else writes to free memory.
      AU_UNSAFE return *reinterpret_cast<const Range *>(address);
    }

    AU_NEEDS_TRUSTED("a free range starts there, or is about to")

    auto write_range(u64 address, const Range &range) -> void
    {
      // SAFETY: the memory is free, and mapped where it is. A unit has room for it, and is aligned for it.
      AU_UNSAFE *reinterpret_cast<Range *>(address) = range;
    }
  } // namespace

  auto RangeList::put(u64 base, u64 size) -> bool
  {
    const u64 end = base + size;
    if (base == 0 || size == 0 || ((base | size) & (m_unit - 1)) != 0 || end < base)
      return false;

    // SAFETY: every address in the list is a free range, and the caller promises that the new one is free as well.
    AU_UNSAFE
    {
      u64 before = 0;
      u64 after = m_first;
      Range before_range{};
      while (after != 0 && after < base)
      {
        before = after;
        before_range = read_range(before);
        after = before_range.next;
      }
      if ((after != 0 && end > after) || (before != 0 && before + before_range.size > base))
        return false;

      Range range{.size = size, .next = after};
      if (after == end)
      {
        const Range after_range = read_range(after);
        range = {.size = size + after_range.size, .next = after_range.next};
      }

      if (before == 0)
      {
        write_range(base, range);
        m_first = base;
      }
      else if (before + before_range.size == base)
      {
        write_range(before, {.size = before_range.size + range.size, .next = range.next});
      }
      else
      {
        write_range(base, range);
        write_range(before, {.size = before_range.size, .next = base});
      }
    }
    m_free_size += size;
    return true;
  }

  auto RangeList::take(u64 size) -> Option<u64>
  {
    AU_ENSURES(address, !address || *address != 0);

    if (size == 0 || (size & (m_unit - 1)) != 0)
      return {};

    // SAFETY: every address in the list is a free range.
    AU_UNSAFE
    {
      u64 before = 0;
      for (u64 at = m_first; at != 0;)
      {
        const Range range = read_range(at);
        if (range.size > size)
        {
          // From its end, so that its entry stays where it is.
          write_range(at, {.size = range.size - size, .next = range.next});
          m_free_size -= size;
          return at + range.size - size;
        }
        if (range.size == size)
        {
          if (before == 0)
            m_first = range.next;
          else
            write_range(before, {.size = read_range(before).size, .next = range.next});
          m_free_size -= size;
          return at;
        }
        before = at;
        at = range.next;
      }
    }
    return {};
  }
} // namespace nos::xtloader
