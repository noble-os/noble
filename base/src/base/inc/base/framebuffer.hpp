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

#include <auxid/bytes.hpp>
#include <auxid/macros.hpp>

#include <memory>
#include <span>

namespace nos::base
{
  using namespace au;

  // Draws into pixels that the firmware or a driver keeps mapped, which it borrows.
  class AU_LIFETIME(memory) IFramebuffer
  {
public:
    struct Pixel
    {
      u8 b{};
      u8 g{};
      u8 r{};
      u8 reserved{};
    };

    static_assert(sizeof(Pixel) == sizeof(u32));

public:
    // `memory` has `stride` pixels for each row. What is outside of it is not drawn.
    static inline auto create_rgbx(std::span<u32> AU_IN(memory) memory, u32 width, u32 height, u32 stride)
        -> std::unique_ptr<IFramebuffer AU_IN(memory)>;
    static inline auto create_bgrx(std::span<u32> AU_IN(memory) memory, u32 width, u32 height, u32 stride)
        -> std::unique_ptr<IFramebuffer AU_IN(memory)>;

    virtual ~IFramebuffer() = default;

public:
    inline auto clear() -> void;

    inline auto put_pixel(u32 x, u32 y, const Pixel &p) -> void;
    inline auto fill_pixels(u32 x, u32 y, u32 w, u32 h, const Pixel &p) -> void;
    // A .pix image is its width, its height, and four bytes for each pixel. One that is too short is not drawn.
    inline auto put_pix_image_topleft(u32 x, u32 y, std::span<const u8> pix_image) -> void;
    inline auto put_pix_image_center(u32 x, u32 y, std::span<const u8> pix_image) -> void;

    virtual auto put_pixel(u32 x, u32 y, u8 b, u8 g, u8 r) -> void = 0;
    virtual auto fill_pixels(u32 x, u32 y, u32 w, u32 h, u8 b, u8 g, u8 r) -> void = 0;
    // `pixels` has `w` pixels for each of the `h` rows.
    virtual auto put_pixels(u32 x, u32 y, std::span<const Pixel> pixels, u32 w, u32 h) -> void = 0;

    virtual auto is_format_bgr() -> bool = 0;

    [[nodiscard]] inline auto get_memory() const -> u32 *
    {
      return m_memory.data();
    }

    [[nodiscard]] inline auto get_width() const -> u32
    {
      return m_width;
    }

    [[nodiscard]] inline auto get_height() const -> u32
    {
      return m_height;
    }

    [[nodiscard]] inline auto get_stride() const -> u32
    {
      return m_stride;
    }

protected:
    IFramebuffer(std::span<u32> AU_IN(memory) memory, u32 width, u32 height, u32 stride)
        : m_memory(memory), m_width(width), m_height(height), m_stride(stride)
    {
    }

    [[nodiscard]] static inline auto as_pixels(std::span<const u8> bytes) -> std::span<const Pixel>
    {
      static_assert(sizeof(Pixel) == 4 && alignof(Pixel) == 1);
      // SAFETY: a Pixel is four bytes without alignment, each byte has a meaning, and only whole pixels are counted.
      AU_UNSAFE return {reinterpret_cast<const Pixel *>(bytes.data()), bytes.size() / sizeof(Pixel)};
    }

    [[nodiscard]] inline auto contains(u32 x, u32 y) const -> bool
    {
      return x < m_width && y < m_height;
    }

    [[nodiscard]] inline auto clip(u32 x, u32 y, u32 &w, u32 &h) const -> bool
    {
      if (!contains(x, y) || w == 0 || h == 0)
        return false;
      if (w > m_width - x)
        w = m_width - x;
      if (h > m_height - y)
        h = m_height - y;
      return true;
    }

    // `count` pixels from (x, y) on. Empty if they are not all in the memory.
    [[nodiscard]] inline auto row(u32 x, u32 y, u32 count) -> std::span<u32>
    {
      const usize at = static_cast<usize>(y) * m_stride + x;
      if (!bytes::fits(m_memory.size(), at, count))
        return {};
      return m_memory.subspan(at, count);
    }

    std::span<u32> AU_IN(memory) m_memory;
    const u32 m_width;
    const u32 m_height;
    const u32 m_stride;
  };
} // namespace nos::base

namespace nos::base
{
  class AU_LIFETIME(memory) FramebufferRGBX final : public IFramebuffer
  {
    static constexpr auto pack(u8 b, u8 g, u8 r) -> u32
    {
      return (static_cast<u32>(b) << 16) | (static_cast<u32>(g) << 8) | (static_cast<u32>(r) << 0);
    }

public:
    FramebufferRGBX(std::span<u32> AU_IN(memory) memory, u32 width, u32 height, u32 stride)
        : IFramebuffer(memory, width, height, stride)
    {
    }

    using IFramebuffer::fill_pixels;
    using IFramebuffer::put_pixel;

    auto is_format_bgr() -> bool override
    {
      return false;
    }

    auto put_pixel(u32 x, u32 y, u8 b, u8 g, u8 r) -> void override
    {
      if (!contains(x, y))
        return;
      for (u32 &pixel : row(x, y, 1))
        pixel = pack(b, g, r);
    }

    auto fill_pixels(u32 x, u32 y, u32 w, u32 h, u8 b, u8 g, u8 r) -> void override
    {
      if (!clip(x, y, w, h))
        return;
      const auto p = pack(b, g, r);
      for (u32 dy = 0; dy < h; dy++)
        for (u32 &pixel : row(x, y + dy, w))
          pixel = p;
    }

    auto put_pixels(u32 x, u32 y, std::span<const Pixel> pixels, u32 w, u32 h) -> void override
    {
      const auto src_stride = w;
      if (!clip(x, y, w, h))
        return;

      for (u32 dy = 0; dy < h; dy++)
      {
        const usize at = static_cast<usize>(dy) * src_stride;
        if (!bytes::fits(pixels.size(), at, w))
          return;
        const auto src = pixels.subspan(at, w);
        usize dx = 0;
        for (u32 &pixel : row(x, y + dy, w))
        {
          pixel = pack(src[dx].b, src[dx].g, src[dx].r);
          ++dx;
        }
      }
    }
  };

  class AU_LIFETIME(memory) FramebufferBGRX final : public IFramebuffer
  {
    static constexpr auto pack(u8 b, u8 g, u8 r) -> u32
    {
      return (static_cast<u32>(r) << 16) | (static_cast<u32>(g) << 8) | (static_cast<u32>(b) << 0);
    }

public:
    FramebufferBGRX(std::span<u32> AU_IN(memory) memory, u32 width, u32 height, u32 stride)
        : IFramebuffer(memory, width, height, stride)
    {
    }

    using IFramebuffer::fill_pixels;
    using IFramebuffer::put_pixel;

    auto is_format_bgr() -> bool override
    {
      return true;
    }

    auto put_pixel(u32 x, u32 y, u8 b, u8 g, u8 r) -> void override
    {
      if (!contains(x, y))
        return;
      for (u32 &pixel : row(x, y, 1))
        pixel = pack(b, g, r);
    }

    auto fill_pixels(u32 x, u32 y, u32 w, u32 h, u8 b, u8 g, u8 r) -> void override
    {
      if (!clip(x, y, w, h))
        return;
      const auto p = pack(b, g, r);
      for (u32 dy = 0; dy < h; dy++)
        for (u32 &pixel : row(x, y + dy, w))
          pixel = p;
    }

    auto put_pixels(u32 x, u32 y, std::span<const Pixel> pixels, u32 w, u32 h) -> void override
    {
      const auto src_stride = w;
      if (!clip(x, y, w, h))
        return;

      for (u32 dy = 0; dy < h; dy++)
      {
        const usize at = static_cast<usize>(dy) * src_stride;
        if (!bytes::fits(pixels.size(), at, w))
          return;
        const auto src = pixels.subspan(at, w);
        usize dx = 0;
        for (u32 &pixel : row(x, y + dy, w))
        {
          pixel = pack(src[dx].b, src[dx].g, src[dx].r) | (static_cast<u32>(src[dx].reserved) << 24);
          ++dx;
        }
      }
    }
  };

  auto IFramebuffer::create_rgbx(std::span<u32> AU_IN(memory) memory, u32 width, u32 height, u32 stride)
      -> std::unique_ptr<IFramebuffer AU_IN(memory)>
  {
    // SAFETY: the new object only borrows `memory`, as the result says.
    AU_UNSAFE return std::make_unique<FramebufferRGBX>(memory, width, height, stride);
  }

  auto IFramebuffer::create_bgrx(std::span<u32> AU_IN(memory) memory, u32 width, u32 height, u32 stride)
      -> std::unique_ptr<IFramebuffer AU_IN(memory)>
  {
    // SAFETY: the new object only borrows `memory`, as the result says.
    AU_UNSAFE return std::make_unique<FramebufferBGRX>(memory, width, height, stride);
  }

  auto IFramebuffer::clear() -> void
  {
    fill_pixels(0, 0, m_width, m_height, 0, 0, 0);
  }

  auto IFramebuffer::put_pixel(u32 x, u32 y, const Pixel &p) -> void
  {
    put_pixel(x, y, p.b, p.g, p.r);
  }

  auto IFramebuffer::put_pix_image_topleft(u32 x, u32 y, std::span<const u8> pix_image) -> void
  {
    const auto w = bytes::try_load_le<u32>(pix_image, 0);
    const auto h = bytes::try_load_le<u32>(pix_image, 4);
    if (w && h)
      put_pixels(x, y, as_pixels(pix_image.subspan(8)), *w, *h);
  }

  auto IFramebuffer::put_pix_image_center(u32 x, u32 y, std::span<const u8> pix_image) -> void
  {
    const auto w = bytes::try_load_le<u32>(pix_image, 0);
    const auto h = bytes::try_load_le<u32>(pix_image, 4);
    if (w && h)
      put_pixels(x - *w / 2, y - *h / 2, as_pixels(pix_image.subspan(8)), *w, *h);
  }

  auto IFramebuffer::fill_pixels(u32 x, u32 y, u32 w, u32 h, const Pixel &p) -> void
  {
    fill_pixels(x, y, w, h, p.b, p.g, p.r);
  }
} // namespace nos::base
