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

#include <auxid/macros.hpp>

#include <concepts>

namespace nos::hal::port
{
  using namespace au;

  // The I/O ports of amd64. arm64 has none: there, reading gives only ones, and writing does nothing.
#if defined(__x86_64__)
  inline constexpr bool EXIST = true;
#else
  inline constexpr bool EXIST = false;
#endif

  template<typename T>
  concept Value = std::same_as<T, u8> || std::same_as<T, u16> || std::same_as<T, u32>;

  template<Value T> AU_NEEDS_TRUSTED("reading the port does not break anything") auto read(u16 port) -> T
  {
    T value = static_cast<T>(~T{0});
#if defined(__x86_64__)
    // SAFETY: the caller promises it.
    AU_UNSAFE
    {
      if constexpr (sizeof(T) == 1)
        __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
      else if constexpr (sizeof(T) == 2)
        __asm__ volatile("inw %1, %0" : "=a"(value) : "Nd"(port));
      else
        __asm__ volatile("inl %1, %0" : "=a"(value) : "Nd"(port));
    }
#else
    static_cast<void>(port);
#endif
    return value;
  }

  template<Value T>
  AU_NEEDS_TRUSTED("writing this to the port does not break anything")
  auto write(u16 port, T value) -> void
  {
#if defined(__x86_64__)
    // SAFETY: the caller promises it.
    AU_UNSAFE
    {
      if constexpr (sizeof(T) == 1)
        __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
      else if constexpr (sizeof(T) == 2)
        __asm__ volatile("outw %0, %1" : : "a"(value), "Nd"(port));
      else
        __asm__ volatile("outl %0, %1" : : "a"(value), "Nd"(port));
    }
#else
    static_cast<void>(port);
    static_cast<void>(value);
#endif
  }
} // namespace nos::hal::port
