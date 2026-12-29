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

#include <fs.hpp>

#include <auxid/bytes.hpp>
#include <auxid/macros.hpp>
#include <efi/device.hpp>
#include <efi/efi.hpp>

#include <span>

namespace nos::loader::fs
{
  using namespace au;
  using namespace efi;

  namespace
  {
    // The device that this program was loaded from.
    auto image_device() -> EfiResult<Device>
    {
      // SAFETY: g_ih is the handle of this program.
      AU_UNSAFE const Device image(g_ih);
      const LoadedImageProtocol *const loaded = AU_TRY(image.find<LoadedImageProtocol>());
      // SAFETY: find() gives no null, and the firmware keeps it as long as the program runs.
      AU_UNSAFE
      {
        if (loaded->device_handle == nullptr)
          return fail(EStatus::InvalidParameter);
        return Device(loaded->device_handle);
      }
    }

    auto open_volume(const Device &device) -> EfiResult<File>
    {
      SimpleFileSystemProtocol *const fs = AU_TRY(device.find<SimpleFileSystemProtocol>());
      FileProtocol *root{};
      // SAFETY: find() gives no null. The firmware writes one pointer.
      AU_UNSAFE AU_TRY_DISCARD(check(fs->open_volume(fs, &root)));
      if (root == nullptr)
        return fail(EStatus::DeviceError);
      // SAFETY: just opened, and nobody else has it.
      AU_UNSAFE return File(root);
    }

    auto open(const File &directory, AU_NULL_TERMINATED const Char16 *name) -> EfiResult<File>
    {
      if (!directory || name == nullptr)
        return fail(EStatus::InvalidParameter);
      FileProtocol *file{};
      // SAFETY: the directory is open, and the name is null-terminated. The firmware writes one pointer.
      AU_UNSAFE AU_TRY_DISCARD(check(directory->open(directory.get(), &file, name, FILE_MODE_READ, 0)));
      if (file == nullptr)
        return fail(EStatus::DeviceError);
      // SAFETY: just opened, and nobody else has it.
      AU_UNSAFE return File(file);
    }

    // Both write how many bytes there are into `size`, or how many are needed if `into` is too small.
    auto get_info(const File &file, std::span<u8> into, Size &size) -> EStatus
    {
      size = into.size();
      if (!file)
        return EStatus::InvalidParameter;
      // SAFETY: the file is open, and the firmware writes at most the size that it gets.
      AU_UNSAFE return file->get_info(file.get(), &FileInfo::GUID, &size, into.data());
    }

    auto read(const File &file, std::span<u8> into, Size &size) -> EStatus
    {
      size = into.size();
      if (!file)
        return EStatus::InvalidParameter;
      // SAFETY: the file is open, and the firmware writes at most the size that it gets.
      AU_UNSAFE return file->read(file.get(), &size, into.data());
    }
  } // namespace

  // SAFETY: only a File calls it, once, with the open file that it owns.
  AU_UNSAFE auto CloseFile::operator()(FileProtocol *file) const -> void
  {
    file->close(file);
  }

  auto open_image_volume() -> EfiResult<File>
  {
    AU_TRY_VAR(device, image_device());
    return open_volume(device);
  }

  auto find_file_on_image_volume(AU_NULL_TERMINATED const Char16 *name) -> EfiResult<File>
  {
    AU_TRY_VAR(root, open_image_volume());
    return open(root, name);
  }

  auto get_image_device_path(AU_NULL_TERMINATED const Char16 *path) -> EfiResult<DevicePathProtocol *>
  {
    AU_TRY_VAR(image, image_device());
    DevicePathProtocol *const device = AU_TRY(image.find<DevicePathProtocol>());
    if (path == nullptr)
      return device;
    // SAFETY: the firmware's own path is whole, and `path` is null-terminated. find() would have failed without the
    // boot services.
    AU_UNSAFE return device->append_file_path(*g_bs, path);
  }

  auto find_file(AU_NULL_TERMINATED const Char16 *name) -> EfiResult<File>
  {
    AU_TRY_VAR(devices, find_devices<SimpleFileSystemProtocol>());

    auto status = EStatus::NotFound;
    for (const Device &device : devices)
    {
      const auto root = open_volume(device);
      if (root.is_err())
        continue;

      auto file = open(root.unwrap(), name);
      if (file.is_ok())
        return file;
      status = file.unwrap_err();
    }
    return fail(status);
  }

  auto read_file(const File &file) -> EfiResult<Vec<u8>>
  {
    Size info_size{};
    static_cast<void>(get_info(file, {}, info_size)); // Only says how much it needs.

    Vec<u8> info;
    info.resize(info_size);
    AU_TRY_DISCARD(check(get_info(file, info, info_size)));
    const auto file_size = bytes::try_load_le<u64>(info, FileInfo::FILE_SIZE_OFFSET);
    if (!file_size)
      return fail(EStatus::DeviceError);

    Vec<u8> data;
    data.resize(*file_size);
    Size read_size{};
    AU_TRY_DISCARD(check(read(file, data, read_size)));
    data.resize(read_size);

    return data;
  }
} // namespace nos::loader::fs
