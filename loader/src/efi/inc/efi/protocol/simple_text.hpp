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

  enum class EScanCode : u16
  {
    Null = 0x00,
    Up = 0x01,
    Down = 0x02,
    Right = 0x03,
    Left = 0x04,
    Home = 0x05,
    End = 0x06,
    Insert = 0x07,
    Delete = 0x08,
    PageUp = 0x09,
    PageDown = 0x0a,
    F1 = 0x0b,
    F10 = 0x14,
    Esc = 0x17,
  };

  inline constexpr Char16 CHAR_NULL = 0x0000;
  inline constexpr Char16 CHAR_BACKSPACE = 0x0008;
  inline constexpr Char16 CHAR_TAB = 0x0009;
  inline constexpr Char16 CHAR_LINEFEED = 0x000a;
  inline constexpr Char16 CHAR_CARRIAGE_RETURN = 0x000d;

  struct InputKey
  {
    EScanCode scan_code;
    Char16 unicode_char;
  };

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to")
      SimpleTextInputProtocol
  {
    static constexpr Guid GUID = "387477c1-69c7-11d2-8e39-00a0c969723b"_guid;

    EStatus(EFIAPI *reset)(SimpleTextInputProtocol *self, bool extended_verification);
    EStatus(EFIAPI *read_key_stroke)(SimpleTextInputProtocol *self, InputKey *key);
    Event wait_for_key;
  };

  struct SimpleTextOutputMode
  {
    i32 max_mode;
    i32 mode;
    i32 attribute;
    i32 cursor_column;
    i32 cursor_row;
    bool cursor_visible;
  };

  enum class ETextColor : Size
  {
    Black = 0x00,
    Blue = 0x01,
    Green = 0x02,
    Cyan = 0x03,
    Red = 0x04,
    Magenta = 0x05,
    Brown = 0x06,
    LightGray = 0x07,
    Bright = 0x08,
    DarkGray = 0x08,
    LightBlue = 0x09,
    LightGreen = 0x0a,
    LightCyan = 0x0b,
    LightRed = 0x0c,
    LightMagenta = 0x0d,
    Yellow = 0x0e,
    White = 0x0f,
  };

  constexpr auto text_attr(ETextColor foreground, ETextColor background = ETextColor::Black) -> Size
  {
    return static_cast<Size>(foreground) | (static_cast<Size>(background) << 4);
  }

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to")
      SimpleTextOutputProtocol
  {
    static constexpr Guid GUID = "387477c2-69c7-11d2-8e39-00a0c969723b"_guid;

    EStatus(EFIAPI *reset)(SimpleTextOutputProtocol *self, bool extended_verification);
    EStatus(EFIAPI *output_string)(SimpleTextOutputProtocol *self, const Char16 *string);
    EStatus(EFIAPI *test_string)(SimpleTextOutputProtocol *self, const Char16 *string);
    EStatus(EFIAPI *query_mode)(SimpleTextOutputProtocol *self, Size mode_number, Size *columns, Size *rows);
    EStatus(EFIAPI *set_mode)(SimpleTextOutputProtocol *self, Size mode_number);
    EStatus(EFIAPI *set_attribute)(SimpleTextOutputProtocol *self, Size attribute);
    EStatus(EFIAPI *clear_screen)(SimpleTextOutputProtocol *self);
    EStatus(EFIAPI *set_cursor_position)(SimpleTextOutputProtocol *self, Size column, Size row);
    EStatus(EFIAPI *enable_cursor)(SimpleTextOutputProtocol *self, bool visible);
    SimpleTextOutputMode *mode;
  };

} // namespace nos::loader::efi
