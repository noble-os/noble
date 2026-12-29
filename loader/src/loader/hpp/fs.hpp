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
#include <efi/efi.hpp>

#include <memory>

namespace nos::loader::fs
{
  using namespace au;

  struct CloseFile
  {
    AU_NEEDS_TRUSTED("file is open, and nobody uses it again")
    AU_TRUSTED("only a File calls it, once, with the open file that it owns")
    auto operator()(efi::FileProtocol *file) const -> void;
  };

  // An open file or directory of the firmware, which is closed at the end of its scope.
  using File = std::unique_ptr<efi::FileProtocol, CloseFile>;

  auto open_image_volume() -> efi::EfiResult<File>;
  auto read_file(const File &file) -> efi::EfiResult<Vec<u8>>;
  auto find_file(AU_NULL_TERMINATED const efi::Char16 *name) -> efi::EfiResult<File>;
  auto find_file_on_image_volume(AU_NULL_TERMINATED const efi::Char16 *name) -> efi::EfiResult<File>;

  // Without a path, the one of the device itself, which belongs to the firmware.
  auto get_image_device_path(AU_NULL_TERMINATED const efi::Char16 *path = nullptr)
      -> efi::EfiResult<efi::DevicePathProtocol *>;
} // namespace nos::loader::fs
