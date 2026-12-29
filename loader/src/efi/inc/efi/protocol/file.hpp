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

#include <efi/types.hpp>

namespace nos::loader::efi
{

  inline constexpr u64 FILE_PROTOCOL_REVISION = 0x00010000;
  inline constexpr u64 FILE_PROTOCOL_REVISION2 = 0x00020000;

  inline constexpr u64 FILE_MODE_READ = 0x0000000000000001ULL;
  inline constexpr u64 FILE_MODE_WRITE = 0x0000000000000002ULL;
  inline constexpr u64 FILE_MODE_CREATE = 0x8000000000000000ULL;

  inline constexpr u64 FILE_READ_ONLY = 0x0000000000000001ULL;
  inline constexpr u64 FILE_HIDDEN = 0x0000000000000002ULL;
  inline constexpr u64 FILE_SYSTEM = 0x0000000000000004ULL;
  inline constexpr u64 FILE_RESERVED = 0x0000000000000008ULL;
  inline constexpr u64 FILE_DIRECTORY = 0x0000000000000010ULL;
  inline constexpr u64 FILE_ARCHIVE = 0x0000000000000020ULL;
  inline constexpr u64 FILE_VALID_ATTR = 0x0000000000000037ULL;

  inline constexpr u64 FILE_POSITION_END = ~0ULL;

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to") FileIoToken
  {
    Event event;
    EStatus status;
    Size buffer_size;
    void *buffer;
  };

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to") FileProtocol
  {
    u64 revision;
    EStatus(EFIAPI *open)(FileProtocol *self, FileProtocol **new_handle, const Char16 *file_name, u64 open_mode,
                          u64 attributes);
    EStatus(EFIAPI *close)(FileProtocol *self);
    EStatus(EFIAPI *delete_file)(FileProtocol *self);
    EStatus(EFIAPI *read)(FileProtocol *self, Size *buffer_size, void *buffer);
    EStatus(EFIAPI *write)(FileProtocol *self, Size *buffer_size, const void *buffer);
    EStatus(EFIAPI *get_position)(FileProtocol *self, u64 *position);
    EStatus(EFIAPI *set_position)(FileProtocol *self, u64 position);
    EStatus(EFIAPI *get_info)(FileProtocol *self, const Guid *information_type, Size *buffer_size, void *buffer);
    EStatus(EFIAPI *set_info)(FileProtocol *self, const Guid *information_type, Size buffer_size, const void *buffer);
    EStatus(EFIAPI *flush)(FileProtocol *self);

    EStatus(EFIAPI *open_ex)(FileProtocol *self, FileProtocol **new_handle, const Char16 *file_name, u64 open_mode,
                             u64 attributes, FileIoToken *token);
    EStatus(EFIAPI *read_ex)(FileProtocol *self, FileIoToken *token);
    EStatus(EFIAPI *write_ex)(FileProtocol *self, FileIoToken *token);
    EStatus(EFIAPI *flush_ex)(FileProtocol *self, FileIoToken *token);
  };

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to")
      SimpleFileSystemProtocol
  {
    static constexpr Guid GUID = "964e5b22-6459-11d2-8e39-00a0c969723b"_guid;
    static constexpr u64 REVISION = 0x00010000;

    u64 revision;
    EStatus(EFIAPI *open_volume)(SimpleFileSystemProtocol *self, FileProtocol **root);
  };

  struct FileInfo
  {
    static constexpr Guid GUID = "09576e92-6d3f-11d2-8e39-00a0c969723b"_guid;
    static constexpr usize FILE_SIZE_OFFSET = 8; // Of file_size.

    u64 size;
    u64 file_size;
    u64 physical_size;
    Time create_time;
    Time last_access_time;
    Time modification_time;
    u64 attribute;
    // The name follows, null-terminated.
  };

  struct FileSystemInfo
  {
    static constexpr Guid GUID = "09576e93-6d3f-11d2-8e39-00a0c969723b"_guid;

    u64 size;
    bool read_only;
    u64 volume_size;
    u64 free_space;
    u32 block_size;
    // The label follows, null-terminated.
  };

} // namespace nos::loader::efi
