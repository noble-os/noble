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

#include <auxid/macros.hpp>

#include <stddef.h>
#include <stdint.h>

namespace
{

  using Word = uintptr_t __attribute__((__may_alias__));
  constexpr size_t K_WORD = sizeof(uintptr_t);
  constexpr size_t K_ALIGN_MASK = K_WORD - 1;

  constexpr uintptr_t K_ONES = ~uintptr_t{0} / 0xff;
  constexpr uintptr_t K_HIGHS = K_ONES * 0x80;

  constexpr auto has_zero_byte(uintptr_t w) -> bool
  {
    return ((w - K_ONES) & ~w & K_HIGHS) != 0;
  }

  auto aligned(const void *p) -> bool
  {
    // SAFETY: only the number is used.
    AU_UNSAFE return (reinterpret_cast<uintptr_t>(p) & K_ALIGN_MASK) == 0;
  }

  AU_NEEDS_TRUSTED("both have n bytes")

  // SAFETY: the caller promises n bytes, and nothing outside of them is touched. A Word may alias every type, and is
  // only used where both are aligned.
  AU_UNSAFE auto copy_forward(unsigned char *d, const unsigned char *s, size_t n) -> void
  {
    if (((reinterpret_cast<uintptr_t>(d) ^ reinterpret_cast<uintptr_t>(s)) & K_ALIGN_MASK) == 0)
    {
      while (n != 0 && !aligned(d))
      {
        *d++ = *s++;
        --n;
      }
      for (; n >= K_WORD; n -= K_WORD, d += K_WORD, s += K_WORD)
        *reinterpret_cast<Word *>(d) = *reinterpret_cast<const Word *>(s);
    }
    while (n-- != 0)
      *d++ = *s++;
  }

  AU_NEEDS_TRUSTED("both have n bytes")

  // SAFETY: the caller promises n bytes, and nothing outside of them is touched. A Word may alias every type, and is
  // only used where both are aligned.
  AU_UNSAFE auto copy_backward(unsigned char *d, const unsigned char *s, size_t n) -> void
  {
    d += n;
    s += n;
    if (((reinterpret_cast<uintptr_t>(d) ^ reinterpret_cast<uintptr_t>(s)) & K_ALIGN_MASK) == 0)
    {
      while (n != 0 && !aligned(d))
      {
        *--d = *--s;
        --n;
      }
      for (; n >= K_WORD; n -= K_WORD)
      {
        d -= K_WORD;
        s -= K_WORD;
        *reinterpret_cast<Word *>(d) = *reinterpret_cast<const Word *>(s);
      }
    }
    while (n-- != 0)
      *--d = *--s;
  }

} // namespace

extern "C"
{

  AU_NEEDS_TRUSTED("both have n bytes, which do not overlap")

  // SAFETY: the caller promises n bytes, and nothing outside of them is touched.
  AU_UNSAFE void *memcpy(void *__restrict dst, const void *__restrict src, size_t n)
  {
    copy_forward(static_cast<unsigned char *>(dst), static_cast<const unsigned char *>(src), n);
    return dst;
  }

  AU_NEEDS_TRUSTED("both have n bytes")

  // SAFETY: the caller promises n bytes, and nothing outside of them is touched. The direction never overwrites what is
  // still to be read.
  AU_UNSAFE void *memmove(void *dst, const void *src, size_t n)
  {
    auto *d = static_cast<unsigned char *>(dst);
    const auto *s = static_cast<const unsigned char *>(src);
    if (reinterpret_cast<uintptr_t>(d) <= reinterpret_cast<uintptr_t>(s))
      copy_forward(d, s, n);
    else
      copy_backward(d, s, n);
    return dst;
  }

  AU_NEEDS_TRUSTED("dst has n bytes")

  // SAFETY: the caller promises n bytes, and nothing outside of them is touched. A Word may alias every type.
  AU_UNSAFE void *memset(void *dst, int value, size_t n)
  {
    auto *d = static_cast<unsigned char *>(dst);
    const auto byte = static_cast<unsigned char>(value);
    while (n != 0 && !aligned(d))
    {
      *d++ = byte;
      --n;
    }
    const uintptr_t pattern = K_ONES * byte;
    for (; n >= K_WORD; n -= K_WORD, d += K_WORD)
      *reinterpret_cast<Word *>(d) = pattern;
    while (n-- != 0)
      *d++ = byte;
    return dst;
  }

  AU_NEEDS_TRUSTED("both have n bytes")

  // SAFETY: the caller promises n bytes, and nothing outside of them is touched. A Word may alias every type.
  AU_UNSAFE int memcmp(const void *lhs, const void *rhs, size_t n)
  {
    const auto *a = static_cast<const unsigned char *>(lhs);
    const auto *b = static_cast<const unsigned char *>(rhs);
    if (aligned(a) && aligned(b))
      for (; n >= K_WORD && *reinterpret_cast<const Word *>(a) == *reinterpret_cast<const Word *>(b);
           n -= K_WORD, a += K_WORD, b += K_WORD)
      {
      }
    for (; n != 0; --n, ++a, ++b)
      if (*a != *b)
        return *a < *b ? -1 : 1;
    return 0;
  }

  AU_NEEDS_TRUSTED("src has n bytes")

  // SAFETY: the caller promises n bytes, and nothing outside of them is touched. A Word may alias every type.
  AU_UNSAFE void *memchr(const void *src, int value, size_t n)
  {
    const auto *p = static_cast<const unsigned char *>(src);
    const auto byte = static_cast<unsigned char>(value);
    while (n != 0 && !aligned(p))
    {
      if (*p == byte)
        return const_cast<unsigned char *>(p);
      ++p;
      --n;
    }
    const uintptr_t pattern = K_ONES * byte;
    for (; n >= K_WORD && !has_zero_byte(*reinterpret_cast<const Word *>(p) ^ pattern); n -= K_WORD)
      p += K_WORD;
    for (; n != 0; --n, ++p)
      if (*p == byte)
        return const_cast<unsigned char *>(p);
    return nullptr;
  }

  AU_NEEDS_TRUSTED("s is null-terminated")

  // SAFETY: the caller promises an end. An aligned Word never crosses into another page, so reading one that has the
  // end in it cannot fault, even if some of its bytes are behind the end.
  AU_UNSAFE size_t strlen(const char *s)
  {
    const char *p = s;
    while (!aligned(p))
    {
      if (*p == '\0')
        return static_cast<size_t>(p - s);
      ++p;
    }
    while (!has_zero_byte(*reinterpret_cast<const Word *>(p)))
      p += K_WORD;
    while (*p != '\0')
      ++p;
    return static_cast<size_t>(p - s);
  }

} // extern "C"
