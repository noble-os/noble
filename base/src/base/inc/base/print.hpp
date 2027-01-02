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

import auxid;

#include <auxid/validator.hpp>

#include <utility>

namespace nos::base
{
  using namespace au;

  auto write(StringView text) noexcept -> void;

  auto write_cstr(AU_NULL_TERMINATED const char *text) noexcept -> void;
  auto write_u64(u64 value) noexcept -> void;
  // With 0x and all 16 digits. Like the others here, it needs no heap, so it also works when something is broken.
  auto write_hex(u64 value) noexcept -> void;

  template<typename... Args> auto print(au::StringView fmt, Args &&...args) -> void
  {
    if constexpr (sizeof...(Args) == 0)
    {
      write(fmt);
    }
    else
    {
      const auto text = au::String::format(fmt, std::forward<Args>(args)...);
      write(text);
    }
  }

  template<typename... Args> auto println(au::StringView fmt, Args &&...args) -> void
  {
    print(fmt, std::forward<Args>(args)...);
    write("\n");
  }
} // namespace nos::base