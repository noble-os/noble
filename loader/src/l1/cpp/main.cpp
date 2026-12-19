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

#include <loader-base/loader-base.hpp>
#include <loader-base/fs.hpp>
#include <auxid/macros.hpp>
#include <base/print.hpp>

namespace nos::loader
{
  auto run() -> efi::EfiResult<>
  {
    efi::g_st->con_out->clear_screen(efi::g_st->con_out);

    AU_TRY_VAR(noble_icon_file, fs::find_file_on_image_volume(u"\\EFI\\NOBLE\\noble-logo-icon.pix"));
    AU_TRY_VAR(noble_icon_pixels, fs::read_file(noble_icon_file));

    while (true)
    {
    }

    return {};
  }
} // namespace nos::loader