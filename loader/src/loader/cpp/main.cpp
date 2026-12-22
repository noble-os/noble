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

#include <l2-handoff.hpp>
#include <fs.hpp>
#include <auxid/macros.hpp>
#include <base/print.hpp>
#include <base/framebuffer.hpp>
#include <cpu-check.hpp>

namespace nos::loader
{
  struct Framebuffer
  {
    efi::GraphicsOutputProtocol *gop{};
    nos::base::IFramebuffer *fb{};
  };

  auto find_linear_fb_gop() -> efi::GraphicsOutputProtocol *
  {
    efi::GraphicsOutputProtocol *result = nullptr;

    static const auto has_linear_fb = [](efi::GraphicsOutputProtocol *gop) -> bool {
      if (!gop || !gop->mode || !gop->mode->info || gop->mode->frame_buffer_base == 0)
        return false;
      const auto format = gop->mode->info->pixel_format;
      return format == efi::EGraphicsPixelFormat::PixelRedGreenBlueReserved8BitPerColor ||
             format == efi::EGraphicsPixelFormat::PixelBlueGreenRedReserved8BitPerColor;
    };

    auto s = efi::g_bs->handle_protocol(efi::g_st->console_out_handle, &efi::GraphicsOutputProtocol::GUID,
                                        (void **) &result);
    if (!efi::is_error(s) && has_linear_fb(result))
      return result;

    efi::Size count = 0;
    efi::Handle *handles = nullptr;
    s = efi::g_bs->locate_handle_buffer(efi::ELocateSearchType::ByProtocol, &efi::GraphicsOutputProtocol::GUID, nullptr,
                                        &count, &handles);
    if (efi::is_error(s))
      return result;

    result = nullptr;

    for (efi::Size i = 0; i < count && !result; ++i)
    {
      void *dev_path = nullptr;
      if (efi::is_error(efi::g_bs->handle_protocol(handles[i], &efi::DevicePathProtocol::GUID, &dev_path)))
        continue;

      if (efi::is_error(efi::g_bs->handle_protocol(handles[i], &efi::GraphicsOutputProtocol::GUID, (void **) &result)))
        continue;

      if (!has_linear_fb(result))
      {
        result = nullptr;
        continue;
      }
    }

    efi::g_bs->free_pool(handles);

    return result;
  }

  auto get_framebuffer() -> Framebuffer
  {
    const auto gop = find_linear_fb_gop();
    if (!gop)
      return {};

    const auto *const info = gop->mode->info;
    auto *const memory = reinterpret_cast<void *>(gop->mode->frame_buffer_base);
    const auto width = info->horizontal_resolution;
    const auto height = info->vertical_resolution;
    const auto stride = info->pixels_per_scan_line;

    if (info->pixel_format == efi::EGraphicsPixelFormat::PixelRedGreenBlueReserved8BitPerColor)
      return {gop, nos::base::IFramebuffer::create_rgbx(memory, width, height, stride)};
    return {gop, nos::base::IFramebuffer::create_bgrx(memory, width, height, stride)};
  }

  auto run() -> efi::EfiResult<>
  {
    efi::g_st->con_out->clear_screen(efi::g_st->con_out);

    {
      const auto result = check_cpu();
      if (result.is_err())
        panic(result.err().c_str());
    }

    const auto [gop, fb] = get_framebuffer();
    if (!gop)
      panic("failed to find a suitable GOP.");

    AU_TRY_VAR(noble_icon_file, fs::find_file_on_image_volume(u"\\EFI\\NOBLE\\noble-logo-mark.pix"));
    AU_TRY_VAR(noble_icon_pixels, fs::read_file(noble_icon_file));
    noble_icon_file->close(noble_icon_file);

    fb->clear();
    fb->put_pix_image_center(fb->get_width() / 2, fb->get_height() / 2, noble_icon_pixels.data());

    base::L2HandoffData handoff_data{
        .gop = gop,
        .fb = fb,
        .logo_mark_pix_data = noble_icon_pixels.data(),
    };

    // efi::Handle l2_handle{};
    // AU_TRY_VAR(path, fs::get_image_device_path(u"\\EFI\\NOBLE\\LOADER.EFI"));
    // AU_TRY_DISCARD(efi::check(efi::g_bs->load_image(false, efi::g_ih, path, nullptr, 0, &l2_handle)));
    // efi::g_bs->free_pool(path);
    //
    // efi::LoadedImageProtocol *l2_loaded_image{};
    // AU_TRY_DISCARD(
    //    efi::check(efi::g_bs->handle_protocol(l2_handle, &efi::LoadedImageProtocol::GUID, (void **)
    //    &l2_loaded_image)));
    // l2_loaded_image->load_options = &handoff_data;
    // l2_loaded_image->load_options_size = sizeof(handoff_data);
    //
    // AU_TRY_DISCARD(efi::check(efi::g_bs->start_image(l2_handle, nullptr, nullptr)));

    while (true)
    {
    }

    return {};
  }
} // namespace nos::loader

#include <platform.hpp>

extern "C"
{
  using namespace nos::loader;

  // MSVC-ABI targets ref this
  int _fltused = 0; // NOLINT(readability-identifier-naming)

  auto EFIAPI efi_main(efi::Handle image_handle, efi::SystemTable *system_table) -> efi::EStatus
  {
    efi::initialize(image_handle, system_table);
    platform::install();

    auto result = run();
    return result.is_ok() ? efi::EStatus::Success : result.unwrap_err();
  }
}