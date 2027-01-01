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

#include <platform.hpp>

#include <efi/efi.hpp>
#include <base/platform.hpp>
#include <auxid/macros.hpp>

#include <array>

namespace nos::loader::platform
{
  struct AU_TRUSTED("the block that this header is in, only used to free it") BlockHeader
  {
    void *pool_block;
  };

  // Prints the text up to its first 0, which it has to have. Without the boot services, there is no console.
  auto output_string(const std::array<efi::Char16, 128> &text) -> void
  {
    if (text.back() != 0)
      return;
    // SAFETY: the text ends at the latest with the last element, and the console is there with the boot services.
    AU_UNSAFE if (efi::g_bs != nullptr && efi::g_st->con_out != nullptr)
        efi::g_st->con_out->output_string(efi::g_st->con_out, text.data());
  }

  auto align_up(usize value, usize align) -> usize
  {
    return (value + align - 1) & ~(align - 1);
  }

  struct UefiPlatform
  {
    // SAFETY: the block has room for the size, the header right before it, and what aligning skips.
    AU_UNSAFE static auto alloc(size_t size, size_t align) -> void *AU_IN(static)
    {
      if (efi::g_bs == nullptr)
        return nullptr;

      if (align < alignof(BlockHeader))
        align = alignof(BlockHeader);
      const usize total = size + sizeof(BlockHeader) + align - 1;
      if (total < size)
        return nullptr;

      void *pool_block{};
      if (is_error(efi::g_bs->allocate_pool(efi::EMemoryType::LoaderData, total, &pool_block)) || pool_block == nullptr)
        return nullptr;

      const usize start = reinterpret_cast<usize>(pool_block) + sizeof(BlockHeader);
      auto *user = reinterpret_cast<u8 *>(align_up(start, align));
      reinterpret_cast<BlockHeader *>(user)[-1].pool_block = pool_block;
      return user;
    }

    AU_NEEDS_TRUSTED("ptr is null, or a block from alloc() that nobody uses again")

    // SAFETY: ptr is null or from alloc(), which put a header right before it.
    AU_UNSAFE static auto free(void *ptr) -> void
    {
      if (ptr == nullptr || efi::g_bs == nullptr)
        return;
      efi::g_bs->free_pool(reinterpret_cast<BlockHeader *>(ptr)[-1].pool_block);
    }

    static auto write(StringView text) -> void
    {
      std::array<efi::Char16, 128> buffer{}; // The last one stays 0.
      usize used = 0;
      const auto put = [&buffer, &used](efi::Char16 c) {
        if (used == buffer.size() - 1)
        {
          output_string(buffer);
          buffer.fill(0);
          used = 0;
        }
        buffer[used++] = c;
      };

      usize at = 0;
      while (at < text.size())
      {
        u32 c = static_cast<u8>(text[at++]);
        const usize extra = c < 0x80 ? 0 : (c >> 5) == 0x6 ? 1 : (c >> 4) == 0xE ? 2 : (c >> 3) == 0x1E ? 3 : 0;
        if (c >= 0x80 && extra == 0)
        {
          c = 0xFFFD;
        }
        else if (extra != 0)
        {
          c &= 0x3Fu >> extra;
          for (usize i = 0; i < extra; ++i)
          {
            if (at == text.size() || (static_cast<u8>(text[at]) & 0xC0) != 0x80)
            {
              c = 0xFFFD;
              break;
            }
            c = (c << 6) | (static_cast<u8>(text[at++]) & 0x3F);
          }
        }
        if (c == '\n')
          put(u'\r');
        put(c > 0xFFFF ? efi::Char16{0xFFFD} : static_cast<efi::Char16>(c));
      }
      if (used != 0)
        output_string(buffer);
    }

    [[noreturn]] static auto halt() -> void
    {
      // [IATODO] Should let the processor sleep.
      while (true)
      {
      }
    }

    static auto random_seed() -> u64
    {
      u64 z = /* [IATODO] Should add the cycle counter. */ 0x9e3779b97f4a7c15ULL;
      z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
      z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
      return z ^ (z >> 31);
    }
  };

  auto install() -> void
  {
    base::platform::install<UefiPlatform>();
  }
} // namespace nos::loader::platform
