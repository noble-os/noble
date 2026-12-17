#include <auxid/freestanding.hpp>

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <new>

namespace
{

  constexpr size_t kDefaultAlign = __STDCPP_DEFAULT_NEW_ALIGNMENT__;

  auto allocate(size_t size, size_t align) noexcept -> void *
  {
    return auxid_heap_alloc(size != 0 ? size : 1, align < kDefaultAlign ? kDefaultAlign : align);
  }

  auto allocate_or_panic(size_t size, size_t align) noexcept -> void *
  {
    void *p = allocate(size, align);
    if (p == nullptr)
      auxid_panic("operator new: out of memory", __FILE__, __LINE__);
    return p;
  }

  auto release(void *p) noexcept -> void
  {
    auxid_heap_free(p, 0, kDefaultAlign);
  }

  auto format_abort(char *out, size_t cap, const char *format, va_list args) noexcept -> void
  {
    size_t at = 0;
    auto put = [&](char c) {
      if (at + 1 < cap)
        out[at++] = c;
    };
    auto put_unsigned = [&](unsigned long long v) {
      char digits[20];
      int n = 0;
      do
      {
        digits[n++] = static_cast<char>('0' + v % 10);
        v /= 10;
      } while (v != 0);
      while (n != 0)
        put(digits[--n]);
    };
    for (const char *f = format; *f != '\0'; ++f)
    {
      if (*f != '%')
      {
        put(*f);
        continue;
      }
      ++f;
      if (*f == 'z')
        ++f;
      switch (*f)
      {
      case 's':
        for (const char *s = va_arg(args, const char *); s != nullptr && *s != '\0'; ++s)
          put(*s);
        break;
      case 'd': {
        long long v = va_arg(args, int);
        if (v < 0)
        {
          put('-');
          v = -v;
        }
        put_unsigned(static_cast<unsigned long long>(v));
        break;
      }
      case 'u':
        put_unsigned(f[-1] == 'z' ? va_arg(args, size_t) : va_arg(args, unsigned));
        break;
      case '%':
        put('%');
        break;
      case '\0':
        --f;
        break;
      default:
        put('%');
        put(*f);
        break;
      }
    }
    if (at != 0 && out[at - 1] == '\n')
      --at;
    out[at] = '\0';
  }

} // namespace

namespace std
{
  const nothrow_t nothrow{};
} // namespace std

namespace std::inline _LIBCPP_ABI_NAMESPACE
{
  [[noreturn]] void __libcpp_verbose_abort(const char *format, ...) noexcept
  {
    char message[256];
    va_list args;
    va_start(args, format);
    format_abort(message, sizeof(message), format, args);
    va_end(args);
    auxid_panic(message, "libc++", 0);
  }
} // namespace std::inline _LIBCPP_ABI_NAMESPACE

auto operator new(size_t size) -> void *
{
  return allocate_or_panic(size, kDefaultAlign);
}

auto operator new[](size_t size) -> void *
{
  return allocate_or_panic(size, kDefaultAlign);
}

auto operator new(size_t size, std::align_val_t align) -> void *
{
  return allocate_or_panic(size, static_cast<size_t>(align));
}

auto operator new[](size_t size, std::align_val_t align) -> void *
{
  return allocate_or_panic(size, static_cast<size_t>(align));
}

auto operator new(size_t size, const std::nothrow_t &) noexcept -> void *
{
  return allocate(size, kDefaultAlign);
}

auto operator new[](size_t size, const std::nothrow_t &) noexcept -> void *
{
  return allocate(size, kDefaultAlign);
}

auto operator new(size_t size, std::align_val_t align, const std::nothrow_t &) noexcept -> void *
{
  return allocate(size, static_cast<size_t>(align));
}

auto operator new[](size_t size, std::align_val_t align, const std::nothrow_t &) noexcept -> void *
{
  return allocate(size, static_cast<size_t>(align));
}

auto operator delete(void *p) noexcept -> void
{
  release(p);
}

auto operator delete[](void *p) noexcept -> void
{
  release(p);
}

auto operator delete(void *p, size_t) noexcept -> void
{
  release(p);
}

auto operator delete[](void *p, size_t) noexcept -> void
{
  release(p);
}

auto operator delete(void *p, std::align_val_t) noexcept -> void
{
  release(p);
}

auto operator delete[](void *p, std::align_val_t) noexcept -> void
{
  release(p);
}

auto operator delete(void *p, size_t, std::align_val_t) noexcept -> void
{
  release(p);
}

auto operator delete[](void *p, size_t, std::align_val_t) noexcept -> void
{
  release(p);
}

auto operator delete(void *p, const std::nothrow_t &) noexcept -> void
{
  release(p);
}

auto operator delete[](void *p, const std::nothrow_t &) noexcept -> void
{
  release(p);
}

auto operator delete(void *p, std::align_val_t, const std::nothrow_t &) noexcept -> void
{
  release(p);
}

auto operator delete[](void *p, std::align_val_t, const std::nothrow_t &) noexcept -> void
{
  release(p);
}
