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

#include <auxid/freestanding.hpp>
#include <auxid/macros.hpp>

#include <stdarg.h>
#include <stddef.h>

#include <array>
#include <new>

namespace
{

  constexpr size_t K_DEFAULT_ALIGN = __STDCPP_DEFAULT_NEW_ALIGNMENT__;

  auto allocate(size_t size, size_t align) noexcept -> void *
  {
    // SAFETY: takes every size and alignment, and gives null if there is no memory.
    AU_UNSAFE return auxid_heap_alloc(size != 0 ? size : 1, align < K_DEFAULT_ALIGN ? K_DEFAULT_ALIGN : align);
  }

  auto allocate_or_panic(size_t size, size_t align) noexcept -> void *
  {
    void *p = allocate(size, align);
    if (p == nullptr)
      auxid_panic("operator new: out of memory", __FILE__, __LINE__);
    return p;
  }

  AU_NEEDS_TRUSTED("p is null, or a block from allocate() that nobody uses again")

  auto release(void *p) noexcept -> void
  {
    // SAFETY: the caller promises the same. The heap does not use the size and the alignment.
    AU_UNSAFE auxid_heap_free(p, 0, K_DEFAULT_ALIGN);
  }

  // Text that is always null-terminated. What does not fit is left out.
  class Message final
  {
public:
    auto put(char c) -> void
    {
      if (m_size + 1 < m_text.size())
        m_text[m_size++] = c;
    }

    auto put(au::StringView text) -> void
    {
      for (const char c : text)
        put(c);
    }

    auto put_unsigned(unsigned long long v) -> void
    {
      std::array<char, 20> digits{};
      size_t at = digits.size();
      do
      {
        digits[--at] = static_cast<char>('0' + v % 10);
        v /= 10;
      } while (v != 0);
      for (; at < digits.size(); ++at)
        put(digits[at]);
    }

    auto drop_last_newline() -> void
    {
      if (m_size != 0 && m_text[m_size - 1] == '\n')
        m_text[--m_size] = '\0';
    }

    AU_NULL_TERMINATED [[nodiscard]] auto c_str() const -> const char *
    {
      // SAFETY: put() never writes the last character, which stays 0.
      AU_UNSAFE return m_text.data();
    }

private:
    std::array<char, 256> m_text{};
    size_t m_size = 0;
  };

  AU_NEEDS_TRUSTED("args are what the format asks for")

  auto format_abort(Message &out, au::StringView format, va_list args) noexcept -> void
  {
    for (size_t at = 0; at < format.size(); ++at)
    {
      if (format[at] != '%')
      {
        out.put(format[at]);
        continue;
      }
      ++at;
      const bool is_size = at < format.size() && format[at] == 'z';
      if (is_size)
        ++at;
      if (at >= format.size())
        break;
      switch (format[at])
      {
      case 's': {
        // SAFETY: the caller promises text here, which is null or null-terminated.
        AU_UNSAFE if (const char *const text = va_arg(args, const char *); text != nullptr)
            out.put(au::StringView(text));
        break;
      }
      case 'd': {
        long long v = 0;
        // SAFETY: the caller promises an int here.
        AU_UNSAFE v = va_arg(args, int);
        if (v < 0)
        {
          out.put('-');
          v = -v;
        }
        out.put_unsigned(static_cast<unsigned long long>(v));
        break;
      }
      case 'u': {
        unsigned long long v = 0;
        // SAFETY: the caller promises a size_t here after a 'z', and an unsigned without it.
        AU_UNSAFE v = is_size ? va_arg(args, size_t) : va_arg(args, unsigned);
        out.put_unsigned(v);
        break;
      }
      case '%':
        out.put('%');
        break;
      default:
        out.put('%');
        out.put(format[at]);
        break;
      }
    }
    out.drop_last_newline();
  }

} // namespace

// NOLINTNEXTLINE
extern "C" auto _purecall() -> int
{
  auxid_panic("pure virtual function called", __FILE__, __LINE__);
}

// NOLINTNEXTLINE
extern "C" auto __cxa_pure_virtual() -> void
{
  auxid_panic("pure virtual function called", __FILE__, __LINE__);
}

namespace std
{
  const nothrow_t nothrow{};
} // namespace std

namespace std::inline _LIBCPP_ABI_NAMESPACE
{
  // SAFETY: only libc++ calls it, whose compiler checks the arguments against the format. The list is ended once.
  AU_UNSAFE [[noreturn]] auto __libcpp_verbose_abort(const char *format, ...) noexcept -> void
  {
    Message message;
    va_list args;
    va_start(args, format);
    format_abort(message, au::StringView(format), args);
    va_end(args);
    auxid_panic(message.c_str(), "libc++", 0);
  }
} // namespace std::inline _LIBCPP_ABI_NAMESPACE

AU_TRUSTED("a new block of the heap, as the language asks for")

auto operator new(size_t size) -> void *
{
  return allocate_or_panic(size, K_DEFAULT_ALIGN);
}

AU_TRUSTED("a new block of the heap, as the language asks for")

auto operator new[](size_t size) -> void *
{
  return allocate_or_panic(size, K_DEFAULT_ALIGN);
}

AU_TRUSTED("a new block of the heap, as the language asks for")

auto operator new(size_t size, std::align_val_t align) -> void *
{
  return allocate_or_panic(size, static_cast<size_t>(align));
}

AU_TRUSTED("a new block of the heap, as the language asks for")

auto operator new[](size_t size, std::align_val_t align) -> void *
{
  return allocate_or_panic(size, static_cast<size_t>(align));
}

AU_TRUSTED("a new block of the heap, as the language asks for")

auto operator new(size_t size, const std::nothrow_t &) noexcept -> void *
{
  return allocate(size, K_DEFAULT_ALIGN);
}

AU_TRUSTED("a new block of the heap, as the language asks for")

auto operator new[](size_t size, const std::nothrow_t &) noexcept -> void *
{
  return allocate(size, K_DEFAULT_ALIGN);
}

AU_TRUSTED("a new block of the heap, as the language asks for")

auto operator new(size_t size, std::align_val_t align, const std::nothrow_t &) noexcept -> void *
{
  return allocate(size, static_cast<size_t>(align));
}

AU_TRUSTED("a new block of the heap, as the language asks for")

auto operator new[](size_t size, std::align_val_t align, const std::nothrow_t &) noexcept -> void *
{
  return allocate(size, static_cast<size_t>(align));
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete(void *p) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete[](void *p) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete(void *p, size_t) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete[](void *p, size_t) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete(void *p, std::align_val_t) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete[](void *p, std::align_val_t) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete(void *p, size_t, std::align_val_t) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete[](void *p, size_t, std::align_val_t) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete(void *p, const std::nothrow_t &) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete[](void *p, const std::nothrow_t &) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete(void *p, std::align_val_t, const std::nothrow_t &) noexcept -> void
{
  release(p);
}

AU_NEEDS_TRUSTED("p is null, or what operator new gave, and nobody uses it again")
AU_TRUSTED("the caller promises the same as release() needs")

auto operator delete[](void *p, std::align_val_t, const std::nothrow_t &) noexcept -> void
{
  release(p);
}
