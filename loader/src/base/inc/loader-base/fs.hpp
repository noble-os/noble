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

#include <efi/efi.hpp>

namespace nos::loader::fs
{
  using namespace au;

  auto open_image_volume() -> efi::EfiResult<efi::FileProtocol *>;
  auto read_file(efi::FileProtocol *file) -> efi::EfiResult<Vec<u8>>;
  auto find_file(const efi::Char16 *name) -> efi::EfiResult<efi::FileProtocol *>;
  auto find_file_on_image_volume(const efi::Char16 *name) -> efi::EfiResult<efi::FileProtocol *>;
  auto get_image_device_path(const efi::Char16 *path = nullptr) -> efi::EfiResult<efi::DevicePathProtocol *>;
} // namespace nos::loader::fs
