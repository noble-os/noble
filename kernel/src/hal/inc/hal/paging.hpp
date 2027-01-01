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

#include <array>

namespace nos::hal
{
  using namespace au;

  inline constexpr u64 PAGE_SIZE = 4096;

  enum class ECache : u8
  {
    WriteBack,      // Normal memory.
    WriteCombining, // Framebuffers.
    Uncached,       // Registers of devices.
  };

  // Everything can be read, and only by the kernel.
  struct PageAccess
  {
    bool write{};
    bool execute{};
    ECache cache{ECache::WriteBack};
  };

  enum class EMapError : u8
  {
    NoMemory,
    BadAddress, // Not a multiple of the page size, or an address that the processor does not have.
    AlreadyMapped,
  };

  // Gives out pages of physical memory, for page tables. `memory` is what an implementation needs to know about it.
  class AU_LIFETIME(memory) IFrameSource
  {
public:
    virtual ~IFrameSource() = default;

    // The address of a page of zeros that nobody else uses, and that can be reached at its physical address. None if
    // there is no memory left.
    virtual auto allocate_frame() -> Option<u64> = 0;
  };

  // Page tables with 4 levels and pages of 4 KiB, 2 MiB and 1 GiB. The tables have to stay reachable at their physical
  // addresses for as long as they are changed.
  class PageTables final
  {
public:
    // amd64 has one root, and arm64 has one for the lower and one for the upper half of the addresses.
    static constexpr usize MAX_ROOT_COUNT = 2;

    [[nodiscard]] static auto create(IFrameSource &frames) -> ResultT<PageTables, EMapError>;

    // Maps with the largest pages that fit. If it fails, a part may be mapped.
    [[nodiscard]] auto map(IFrameSource &frames, u64 virtual_address, u64 physical_address, u64 size,
                           const PageAccess &access) -> ResultT<void, EMapError>;

    [[nodiscard]] auto roots() const -> const std::array<u64, MAX_ROOT_COUNT> &
    {
      return m_roots;
    }

private:
    PageTables() = default;

    std::array<u64, MAX_ROOT_COUNT> m_roots{};
  };
} // namespace nos::hal
