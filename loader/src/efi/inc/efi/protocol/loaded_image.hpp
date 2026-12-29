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

#include <efi/system_table.hpp>

namespace nos::loader::efi
{

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to")
      LoadedImageProtocol
  {
    static constexpr Guid GUID = "5b1b31a1-9562-11d2-8e3f-00a0c969723b"_guid;

    static constexpr Guid DEVICE_PATH_GUID = "bc62157e-3e33-4fec-9920-2d3b36d750df"_guid;
    static constexpr u32 REVISION = 0x1000;

    u32 revision;
    Handle parent_handle;
    SystemTable *system_table;

    Handle device_handle;
    DevicePathProtocol *file_path;
    void *reserved;

    u32 load_options_size;
    void *load_options;

    void *image_base;
    u64 image_size;
    EMemoryType image_code_type;
    EMemoryType image_data_type;
    EStatus(EFIAPI *unload)(Handle image_handle);
  };

  static_assert(sizeof(LoadedImageProtocol) == 96);

} // namespace nos::loader::efi
