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

#include <efi/types.hpp>

namespace nos::loader::efi
{

  enum class EDevicePathType : u8
  {
    Hardware = 0x01,
    Acpi = 0x02,
    Messaging = 0x03,
    Media = 0x04,
    Bbs = 0x05,
    End = 0x7f,
  };

  inline constexpr u8 END_ENTIRE_DEVICE_PATH_SUBTYPE = 0xff;
  inline constexpr u8 END_INSTANCE_DEVICE_PATH_SUBTYPE = 0x01;

  struct DevicePathProtocol
  {
    static constexpr Guid GUID = "09576e91-6d3f-11d2-8e39-00a0c969723b"_guid;

    EDevicePathType type;
    u8 sub_type;
    u8 length[2];

    constexpr auto node_length() const -> u16
    {
      return static_cast<u16>(length[0] | (length[1] << 8));
    }

    constexpr auto is_end() const -> bool
    {
      return type == EDevicePathType::End && sub_type == END_ENTIRE_DEVICE_PATH_SUBTYPE;
    }

    auto next() const -> const DevicePathProtocol *
    {
      return reinterpret_cast<const DevicePathProtocol *>(reinterpret_cast<const u8 *>(this) + node_length());
    }
  };

  static_assert(sizeof(DevicePathProtocol) == 4);

} // namespace nos::loader::efi
