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

  struct PixelBitmask
  {
    u32 red_mask;
    u32 green_mask;
    u32 blue_mask;
    u32 reserved_mask;
  };

  enum class EGraphicsPixelFormat : u32
  {
    PixelRedGreenBlueReserved8BitPerColor,
    PixelBlueGreenRedReserved8BitPerColor,
    PixelBitMask,
    PixelBltOnly,
    PixelFormatMax
  };

  struct GraphicsOutputModeInformation
  {
    u32 version;
    u32 horizontal_resolution;
    u32 vertical_resolution;
    EGraphicsPixelFormat pixel_format;
    PixelBitmask pixel_information;
    u32 pixels_per_scan_line;
  };

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to")
      GraphicsOutputProtocolMode
  {
    u32 max_mode;
    u32 mode;
    GraphicsOutputModeInformation *info;
    Size size_of_info;
    PhysicalAddress frame_buffer_base;
    Size frame_buffer_size;
  };

  struct GraphicsOutputBltPixel
  {
    u8 blue;
    u8 green;
    u8 red;
    u8 reserved;
  };

  enum class EGraphicsOutputBltOperation : u32
  {
    BltVideoFill,
    BltVideoToBltBuffer,
    BltBufferToVideo,
    BltVideoToVideo,
    GraphicsOutputBltOperationMax
  };

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to")
      GraphicsOutputProtocol
  {
    static constexpr Guid GUID = "9042a9de-23dc-4a38-96fb-7aded080516a"_guid;

    EStatus(EFIAPI *query_mode)(GraphicsOutputProtocol *self, u32 mode_number, Size *size_of_info,
                                GraphicsOutputModeInformation **info);
    EStatus(EFIAPI *set_mode)(GraphicsOutputProtocol *self, u32 mode_number);
    EStatus(EFIAPI *blt)(GraphicsOutputProtocol *self, GraphicsOutputBltPixel *blt_buffer,
                         EGraphicsOutputBltOperation blt_operation, Size source_x, Size source_y, Size destination_x,
                         Size destination_y, Size width, Size height, Size delta);
    GraphicsOutputProtocolMode *mode;
  };

  static_assert(sizeof(GraphicsOutputModeInformation) == 36);
  static_assert(sizeof(GraphicsOutputProtocolMode) == 40);

} // namespace nos::loader::efi
