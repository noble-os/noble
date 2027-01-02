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

namespace nos::xtloader
{
  using namespace au;

  // Free memory, as a list of ranges in the order of their addresses. Ranges that touch become one. Each range has its
  // entry of the list in its own first bytes, so this needs no other memory.
  class RangeList final
  {
public:
    // All addresses and sizes are multiples of `unit`, which is a power of two and at least 16.
    constexpr explicit RangeList(u64 unit) : m_unit(unit)
    {
    }

    // Adds free memory. False if that is not possible, because a part of it is free already, or it is not made of whole
    // units.
    AU_NEEDS_TRUSTED("the memory is mapped where it is, and nobody uses it until take() gives it out")
    [[nodiscard]] auto put(u64 base, u64 size) -> bool;

    // Takes memory out of the first range that is large enough. Its content is anything. None if there is no such
    // range.
    [[nodiscard]] auto take(u64 size) -> Option<u64>;

    [[nodiscard]] constexpr auto free_size() const -> u64
    {
      return m_free_size;
    }

private:
    u64 m_unit;
    u64 m_first = 0; // The address of the first range. 0 if there is none.
    u64 m_free_size = 0;
  };
} // namespace nos::xtloader
