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
#include <efi/types.hpp>

namespace nos::loader::efi
{
  struct BootServices;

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
  inline constexpr u8 FILE_PATH_MEDIA_DEVICE_PATH_SUBTYPE = 0x04;

  // The first node of a path. The others follow right behind it, so a copy of one node is not a path.
  struct DevicePathProtocol
  {
    static constexpr Guid GUID = "09576e91-6d3f-11d2-8e39-00a0c969723b"_guid;

    EDevicePathType type;
    u8 sub_type;
    u8 length[2];

    [[nodiscard]] constexpr auto node_length() const -> u16
    {
      return static_cast<u16>(length[0] | (length[1] << 8));
    }

    [[nodiscard]] constexpr auto is_end() const -> bool
    {
      return type == EDevicePathType::End && sub_type == END_ENTIRE_DEVICE_PATH_SUBTYPE;
    }

    AU_NEEDS_TRUSTED("another node follows this one, in the same memory")

    [[nodiscard]] auto next() const -> const DevicePathProtocol *
    {
      // SAFETY: the caller promises that the next node is where this one ends. Nodes have no alignment.
      AU_UNSAFE return reinterpret_cast<const DevicePathProtocol *>(reinterpret_cast<const u8 *>(this) + node_length());
    }

    static constexpr auto header(EDevicePathType type, u8 sub_type, u16 length) -> DevicePathProtocol
    {
      return {type, sub_type, {static_cast<u8>(length), static_cast<u8>(length >> 8)}};
    }

    static constexpr auto end_entire() -> DevicePathProtocol
    {
      return header(EDevicePathType::End, END_ENTIRE_DEVICE_PATH_SUBTYPE, sizeof(DevicePathProtocol));
    }

    AU_NEEDS_TRUSTED("this is a whole device path, with its end or max_nodes nodes")

    [[nodiscard]] auto device_path_size_without_end(unsigned max_nodes = 64) const -> Size
    {
      // SAFETY: the caller promises the same.
      AU_UNSAFE return device_path_size_without_end(this, max_nodes);
    }

    AU_NEEDS_TRUSTED("this is a whole device path, path is null-terminated, and bs are the boot services")

    [[nodiscard]] auto append_file_path(BootServices &bs, const Char16 *path) const -> EfiResult<DevicePathProtocol *>
    {
      // SAFETY: the caller promises the same.
      AU_UNSAFE return append_file_path(bs, this, path);
    }

    AU_NEEDS_TRUSTED("path is a whole device path, with its end or max_nodes nodes")
    static auto device_path_size_without_end(const DevicePathProtocol *path, unsigned max_nodes = 64) -> Size;

    // A new path in pool memory, which the caller frees: `device`, and then the file.
    AU_NEEDS_TRUSTED("device is a whole device path, path is null-terminated, and bs are the boot services")
    static auto append_file_path(BootServices &bs, const DevicePathProtocol *device, const Char16 *path)
        -> EfiResult<DevicePathProtocol *>;
  };

  static_assert(sizeof(DevicePathProtocol) == 4);
  static_assert(alignof(DevicePathProtocol) == 1, "device path nodes are only byte-aligned");
} // namespace nos::loader::efi
