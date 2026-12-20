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
#include <loader-base/l2-handoff.hpp>
#include <loader-base/fs.hpp>
#include <auxid/macros.hpp>
#include <base/print.hpp>

namespace nos::loader
{
  auto run() -> efi::EfiResult<>
  {
    efi::LoadedImageProtocol *loaded_image{};
    AU_TRY_DISCARD(
        efi::check(efi::g_bs->handle_protocol(efi::g_ih, &efi::LoadedImageProtocol::GUID, (void **) &loaded_image)));

    if (loaded_image->load_options_size != sizeof(base::L2HandoffData))
      panic("invalid data was passed in load options.");
    const auto handoff_data = (base::L2HandoffData *) loaded_image->load_options;
    const auto fb = handoff_data->fb;

    AU_TRY_VAR(noble_text_logo_file, fs::find_file_on_image_volume(u"\\EFI\\NOBLE\\noble-logo-text.pix"));
    AU_TRY_VAR(noble_text_logo_pixels, fs::read_file(noble_text_logo_file));
    noble_text_logo_file->close(noble_text_logo_file);

    fb->clear();

    const auto gap = 50;
    fb->put_pix_image_center(fb->get_width() / 2, fb->get_height() / 2 - gap, handoff_data->logo_mark_pix_data);
    fb->put_pix_image_center(fb->get_width() / 2, fb->get_height() / 2 + gap, noble_text_logo_pixels.data());

    efi::g_st->con_out->output_string(efi::g_st->con_out, u"L2 SUCCESS\r\n");

    while (true)
    {
    }

    return {};
  }
} // namespace nos::loader