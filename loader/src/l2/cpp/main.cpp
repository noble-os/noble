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
#include <auxid/macros.hpp>
#include <base/print.hpp>

namespace nos::loader
{
  auto run() -> efi::EfiResult<>
  {
    efi::LoadedImageProtocol *loaded_image{};
    AU_TRY_DISCARD(
        efi::check(efi::g_bs->handle_protocol(efi::g_ih, &efi::LoadedImageProtocol::GUID, (void **) &loaded_image)));

    if (loaded_image->load_options_size != sizeof(void *))
      panic("invalid data was passed in load options.");
    const auto gop = (efi::GraphicsOutputProtocol *) loaded_image->load_options;

    // const auto screen_w = gop->mode->info->horizontal_resolution;
    // const auto screen_h = gop->mode->info->vertical_resolution;
    // efi::GraphicsOutputBltPixel red = {0, 100, 255, 0};
    // gop->blt(gop, &red, efi::EGraphicsOutputBltOperation::BltVideoFill, 0, 0, 0, 0, screen_w, screen_h, 0);

    base::print("Hello from Noble Loader 2!");

    while (true)
    {
    }

    return {};
  }
} // namespace nos::loader