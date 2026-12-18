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

#include <loader.hpp>
#include <base/print.hpp>

namespace nos::loader
{
  auto run() -> efi::EfiResult<>
  {
    base::print("Hello from Noble Loader!");

    while (true)
    {
    }

    return {};
  }
} // namespace nos::loader

#include <base/platform.hpp>

namespace nos::loader
{
  struct BlockHeader
  {
    void *pool_block;
  };

  auto align_up(usize value, usize align) -> usize
  {
    return (value + align - 1) & ~(align - 1);
  }

  struct UefiPlatform
  {
    static auto alloc(size_t size, size_t align) -> void *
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

    static auto free(void *ptr) -> void
    {
      if (ptr == nullptr || efi::g_bs == nullptr)
        return;
      efi::g_bs->free_pool(reinterpret_cast<BlockHeader *>(ptr)[-1].pool_block);
    }

    static auto write(const char *text, size_t length) -> void
    {
      if (efi::g_bs == nullptr || efi::g_st->con_out == nullptr)
        return;

      efi::Char16 buffer[128];
      usize used = 0;
      auto flush = [&] {
        buffer[used] = 0;
        efi::g_st->con_out->output_string(efi::g_st->con_out, buffer);
        used = 0;
      };
      auto put = [&](efi::Char16 c) {
        if (used == sizeof(buffer) / sizeof(buffer[0]) - 1)
          flush();
        buffer[used++] = c;
      };

      const auto *p = reinterpret_cast<const u8 *>(text);
      const auto *end = p + length;
      while (p < end)
      {
        u32 c = *p++;
        usize extra = c < 0x80 ? 0 : (c >> 5) == 0x6 ? 1 : (c >> 4) == 0xE ? 2 : (c >> 3) == 0x1E ? 3 : 0;
        if (c >= 0x80 && extra == 0)
        {
          c = 0xFFFD;
        }
        else if (extra != 0)
        {
          c &= 0x3F >> extra;
          for (usize i = 0; i < extra; ++i)
          {
            if (p == end || (*p & 0xC0) != 0x80)
            {
              c = 0xFFFD;
              break;
            }
            c = (c << 6) | (*p++ & 0x3F);
          }
        }
        if (c == '\n')
          put(u'\r');
        put(c > 0xFFFF ? efi::Char16{0xFFFD} : static_cast<efi::Char16>(c));
      }
      if (used != 0)
        flush();
    }

    [[noreturn]] static auto halt() -> void
    {
      // [IATODO] need HAL hal::halt();
      while (true)
      {
      }
    }

    static auto random_seed() -> u64
    {
      u64 z = /* [IATODO] need HAL hal::cycles() + */ 0x9e3779b97f4a7c15ULL;
      z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
      z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
      return z ^ (z >> 31);
    }
  };
} // namespace nos::loader

extern "C"
{
  using namespace nos::loader;

  int _fltused = 0; // MSVC-ABI targets ref this

  auto EFIAPI efi_main(efi::Handle image_handle, efi::SystemTable *system_table) -> efi::EStatus
  {
    efi::initialize(image_handle, system_table);
    nos::base::platform::install<UefiPlatform>();

    auto result = run();
    return result.is_ok() ? efi::EStatus::Success : result.unwrap_err();
  }
}