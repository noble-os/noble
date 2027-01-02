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

#include <hal/serial.hpp>

#include <auxid/macros.hpp>

namespace nos::hal
{
  namespace
  {
    constexpr u16 COM1 = 0x3f8;

    // Registers of a 16550, from the first port on.
    constexpr u16 DATA = 0;
    constexpr u16 INTERRUPT_ENABLE = 1;
    constexpr u16 FIFO_CONTROL = 2;
    constexpr u16 LINE_CONTROL = 3;
    constexpr u16 MODEM_CONTROL = 4;
    constexpr u16 LINE_STATUS = 5;
    constexpr u16 SCRATCH = 7;

    constexpr u8 LINE_8N1 = 0x03;
    constexpr u8 LINE_DIVISOR = 0x80; // The first two registers are the divisor of the baud rate.
    constexpr u8 FIFO_ON_AND_EMPTY = 0x07;
    constexpr u8 MODEM_READY = 0x03;
    constexpr u8 STATUS_CAN_WRITE = 0x20;

    constexpr u32 MAX_WAIT = 100000;

    AU_NEEDS_TRUSTED("writing this to the port does not break anything")

    auto write_port(u16 port, u8 value) -> void
    {
      // SAFETY: the caller promises it.
      AU_UNSAFE
      {
        __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
      }
    }

    AU_NEEDS_TRUSTED("reading the port does not break anything")

    auto read_port(u16 port) -> u8
    {
      u8 value = 0;
      // SAFETY: the caller promises it.
      AU_UNSAFE
      {
        __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
      }
      return value;
    }
  } // namespace

  auto SerialPort::open(u64) -> SerialPort
  {
    // SAFETY: these ports are COM1 on every PC that has one, and otherwise nothing. The caller promises that nobody
    // else uses it.
    AU_UNSAFE
    {
      // If there is no port, this does not keep its value.
      constexpr u8 pattern = 0x5a;
      write_port(COM1 + SCRATCH, pattern);
      if (read_port(COM1 + SCRATCH) != pattern)
        return {};

      write_port(COM1 + INTERRUPT_ENABLE, 0);
      write_port(COM1 + LINE_CONTROL, LINE_DIVISOR);
      write_port(COM1 + DATA, 1); // 115200 / 1
      write_port(COM1 + INTERRUPT_ENABLE, 0);
      write_port(COM1 + LINE_CONTROL, LINE_8N1);
      write_port(COM1 + FIFO_CONTROL, FIFO_ON_AND_EMPTY);
      write_port(COM1 + MODEM_CONTROL, MODEM_READY);
    }
    return SerialPort(COM1);
  }

  auto SerialPort::register_page() const -> u64
  {
    return 0;
  }

  auto SerialPort::write(u8 byte) -> void
  {
    if (!is_open())
      return;
    // SAFETY: open() found the port there.
    AU_UNSAFE
    {
      for (u32 i = 0; i < MAX_WAIT && (read_port(COM1 + LINE_STATUS) & STATUS_CAN_WRITE) == 0; ++i)
        __asm__ volatile("pause");
      write_port(COM1 + DATA, byte);
    }
  }
} // namespace nos::hal
