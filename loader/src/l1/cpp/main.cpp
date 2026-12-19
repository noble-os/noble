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

namespace nos::loader::efi
{
  auto get_current_disk_path() -> EfiResult<DevicePathProtocol *>
  {
    LoadedImageProtocol *loaded{};
    AU_TRY_DISCARD(check(g_bs->handle_protocol(g_ih, &LoadedImageProtocol::GUID, reinterpret_cast<void **>(&loaded))));
    if (loaded == nullptr || loaded->device_handle == nullptr)
      return fail(EStatus::InvalidParameter);

    DevicePathProtocol *device{};
    AU_TRY_DISCARD(check(
        g_bs->handle_protocol(loaded->device_handle, &DevicePathProtocol::GUID, reinterpret_cast<void **>(&device))));
    if (device == nullptr)
      return fail(EStatus::InvalidParameter);

    return device;
  }

  auto find_file(const Char16 *name) -> EfiResult<FileProtocol *>
  {
    Handle *fs_handles{};
    Size fs_handle_count{};
    AU_TRY_DISCARD(check(g_bs->locate_handle_buffer(ELocateSearchType::ByProtocol, &SimpleFileSystemProtocol::GUID,
                                                    nullptr, &fs_handle_count, &fs_handles)));

    auto status = EStatus::NotFound;
    FileProtocol *file{};
    for (Size i = 0; i < fs_handle_count; i++)
    {
      SimpleFileSystemProtocol *fs{};
      if (is_error(
              g_bs->handle_protocol(fs_handles[i], &SimpleFileSystemProtocol::GUID, reinterpret_cast<void **>(&fs))))
        continue;

      FileProtocol *root{};
      if (is_error(fs->open_volume(fs, &root)))
        continue;

      status = root->open(root, &file, name, FILE_MODE_READ, 0);
      root->close(root);
      if (!is_error(status))
        break;
    }

    g_bs->free_pool(fs_handles);

    AU_TRY_DISCARD(check(status));
    return file;
  }

  auto read_file(FileProtocol *file) -> EfiResult<Vec<u8>>
  {
    Size info_size{};
    file->get_info(file, &FileInfo::GUID, &info_size, nullptr);

    Vec<u8> info_buffer;
    info_buffer.resize(info_size);
    AU_TRY_DISCARD(check(file->get_info(file, &FileInfo::GUID, &info_size, info_buffer.data())));
    const auto *info = reinterpret_cast<const FileInfo *>(info_buffer.data());

    Vec<u8> data;
    data.resize(info->file_size);
    Size read_size = data.size();
    AU_TRY_DISCARD(check(file->read(file, &read_size, data.data())));
    data.resize(read_size);

    return data;
  }

} // namespace nos::loader::efi

namespace nos::loader
{
  auto run() -> efi::EfiResult<>
  {
    efi::g_st->con_out->clear_screen(efi::g_st->con_out);

    base::print("Hello from Noble Loader!");

    while (true)
    {
    }

    return {};
  }
} // namespace nos::loader