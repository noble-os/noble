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
#include <base/xtloader.hpp>
#include <efi/memory_map.hpp>

#include <span>

namespace nos::loader
{
  using namespace au;

  using base::xtloader::EMemoryRegionType;
  using base::xtloader::MemoryRegion;

  // How many regions build_memory_regions() needs room for, even if the map is read again and has grown.
  auto memory_region_capacity(const efi::MemoryMap &map, usize extra_count) -> usize;

  // Writes the regions of `map` into `into`, and then those of `extra` over them. Gives how many there are, or 0 if
  // there is no room. Neither allocates nor prints, so it also works without the boot services.
  auto build_memory_regions(const efi::MemoryMap &map, std::span<const MemoryRegion> extra,
                            std::span<MemoryRegion> into) -> usize;

  auto to_string(EMemoryRegionType type) -> StringView AU_IN(static);
} // namespace nos::loader
