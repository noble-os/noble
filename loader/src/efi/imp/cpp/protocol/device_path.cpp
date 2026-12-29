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

#include <auxid/macros.hpp>

#include <efi/protocol/device_path.hpp>
#include <efi/system_table.hpp>
#include <efi/types.hpp>

namespace nos::loader::efi
{
  // SAFETY: the caller promises that the nodes follow each other up to the end, and next() is only taken before it.
  AU_UNSAFE auto DevicePathProtocol::device_path_size_without_end(const DevicePathProtocol *path, unsigned max_nodes)
      -> Size
  {
    const auto *base = reinterpret_cast<const u8 *>(path);
    const DevicePathProtocol *node = path;
    for (unsigned i = 0; i < max_nodes; ++i)
    {
      if (node->node_length() < sizeof(DevicePathProtocol))
        return 0;
      if (node->is_end())
        return static_cast<Size>(reinterpret_cast<const u8 *>(node) - base);
      node = node->next();
    }
    return 0;
  }

  // SAFETY: the pool memory has room for the three parts that are copied into it: the nodes of device without its end,
  // the node with the file, and a new end. The caller promises that device and path have ends.
  AU_UNSAFE auto DevicePathProtocol::append_file_path(BootServices &bs, const DevicePathProtocol *device,
                                                      const Char16 *path) -> EfiResult<DevicePathProtocol *>
  {
    const Size prefix = device_path_size_without_end(device);
    if (prefix == 0)
      return fail(EStatus::InvalidParameter);

    Size path_chars = 0;
    while (path[path_chars] != 0)
      ++path_chars;
    const Size path_bytes = (path_chars + 1) * sizeof(Char16);
    const Size node_length = sizeof(DevicePathProtocol) + path_bytes;
    if (node_length > 0xffff)
      return fail(EStatus::InvalidParameter);

    void *buffer{};
    AU_TRY_DISCARD(
        check(bs.allocate_pool(EMemoryType::LoaderData, prefix + node_length + sizeof(DevicePathProtocol), &buffer)));
    if (buffer == nullptr)
      return fail(EStatus::OutOfResources);

    auto *out = static_cast<u8 *>(buffer);
    __builtin_memcpy(out, device, prefix);
    out += prefix;

    const auto node = DevicePathProtocol::header(EDevicePathType::Media, FILE_PATH_MEDIA_DEVICE_PATH_SUBTYPE,
                                                 static_cast<u16>(node_length));
    __builtin_memcpy(out, &node, sizeof node);
    __builtin_memcpy(out + sizeof node, path, path_bytes);
    out += node_length;

    const auto end = DevicePathProtocol::end_entire();
    __builtin_memcpy(out, &end, sizeof end);

    return static_cast<DevicePathProtocol *>(buffer);
  }
} // namespace nos::loader::efi
