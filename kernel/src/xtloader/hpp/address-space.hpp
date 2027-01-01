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

#include <base/xtloader.hpp>
#include <frame-allocator.hpp>
#include <hal/paging.hpp>

#include <span>

namespace nos::xtloader
{
  using namespace au;

  // Maps all memory at its physical address. Only the code of the XT loader can be executed, and then not written.
  // Address 0 and everything that is reserved, bad or unknown is not mapped, so using it is an exception.
  [[nodiscard]] auto map_memory(hal::PageTables &tables, FrameAllocator &frames,
                                std::span<const base::xtloader::MemoryRegion> regions) -> ResultT<void, hal::EMapError>;

  // Allocates a stack, and maps it in the upper half of the addresses with nothing around it, so that an overflow is an
  // exception. Gives the address where it ends.
  [[nodiscard]] auto map_stack(hal::PageTables &tables, FrameAllocator &frames) -> ResultT<u64, hal::EMapError>;
} // namespace nos::xtloader
