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

  enum class EParityType : u32
  {
    DefaultParity,
    NoParity,
    EvenParity,
    OddParity,
    MarkParity,
    SpaceParity
  };

  enum class EStopBitsType : u32
  {
    DefaultStopBits,
    OneStopBit,
    OneFiveStopBits,
    TwoStopBits
  };

  inline constexpr u32 SERIAL_DATA_TERMINAL_READY = 0x0001;
  inline constexpr u32 SERIAL_REQUEST_TO_SEND = 0x0002;
  inline constexpr u32 SERIAL_CLEAR_TO_SEND = 0x0010;
  inline constexpr u32 SERIAL_DATA_SET_READY = 0x0020;
  inline constexpr u32 SERIAL_RING_INDICATE = 0x0040;
  inline constexpr u32 SERIAL_CARRIER_DETECT = 0x0080;
  inline constexpr u32 SERIAL_INPUT_BUFFER_EMPTY = 0x0100;
  inline constexpr u32 SERIAL_OUTPUT_BUFFER_EMPTY = 0x0200;
  inline constexpr u32 SERIAL_HARDWARE_LOOPBACK_ENABLE = 0x1000;
  inline constexpr u32 SERIAL_SOFTWARE_LOOPBACK_ENABLE = 0x2000;
  inline constexpr u32 SERIAL_HARDWARE_FLOW_CONTROL_ENABLE = 0x4000;

  struct SerialIoMode
  {
    u32 control_mask;
    u32 timeout;
    u64 baud_rate;
    u32 receive_fifo_depth;
    u32 data_bits;
    EParityType parity;
    EStopBitsType stop_bits;
  };

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to") SerialIoProtocol
  {
    static constexpr Guid GUID = "bb25cf6f-f1d4-11d2-9a0c-0090273fc1fd"_guid;
    static constexpr Guid TERMINAL_DEVICE_TYPE_GUID = "6ad9a60f-5815-4c7c-8a10-5053d2bf7a1b"_guid;
    static constexpr u32 REVISION = 0x00010000;
    static constexpr u32 REVISION1P1 = 0x00010001;

    u32 revision;
    EStatus(EFIAPI *reset)(SerialIoProtocol *self);

    EStatus(EFIAPI *set_attributes)(SerialIoProtocol *self, u64 baud_rate, u32 receive_fifo_depth, u32 timeout,
                                    EParityType parity, u8 data_bits, EStopBitsType stop_bits);
    EStatus(EFIAPI *set_control)(SerialIoProtocol *self, u32 control);
    EStatus(EFIAPI *get_control)(SerialIoProtocol *self, u32 *control);

    EStatus(EFIAPI *write)(SerialIoProtocol *self, Size *buffer_size, const void *buffer);
    EStatus(EFIAPI *read)(SerialIoProtocol *self, Size *buffer_size, void *buffer);
    SerialIoMode *mode;
    const Guid *device_type_guid;
  };

  static_assert(sizeof(SerialIoMode) == 32);

} // namespace nos::loader::efi
