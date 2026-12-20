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

#include <string.h>

namespace nos::base
{
  using namespace au;

  class IFramebuffer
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
    static inline auto create_rgbx(void *memory, u32 width, u32 height, u32 stride) -> IFramebuffer *;
    static inline auto create_bgrx(void *memory, u32 width, u32 height, u32 stride) -> IFramebuffer *;

    virtual ~IFramebuffer() = default;

public:
    inline auto clear() -> void;

    inline auto put_pixel(u32 x, u32 y, const Pixel &p) -> void;
    inline auto fill_pixels(u32 x, u32 y, u32 w, u32 h, const Pixel &p) -> void;
    inline auto put_pix_image_topleft(u32 x, u32 y, const u8 *pix_image_buffer) -> void;
    inline auto put_pix_image_center(u32 x, u32 y, const u8 *pix_image_buffer) -> void;

    virtual auto put_pixel(u32 x, u32 y, u8 b, u8 g, u8 r) -> void = 0;
    virtual auto fill_pixels(u32 x, u32 y, u32 w, u32 h, u8 b, u8 g, u8 r) -> void = 0;
    virtual auto put_pixels(u32 x, u32 y, const Pixel *pixels, u32 w, u32 h) -> void = 0;

    [[nodiscard]] inline auto get_width() const -> u32
    {
      return m_width;
    }

    [[nodiscard]] inline auto get_height() const -> u32
    {
      return m_height;
    }

protected:
    IFramebuffer(void *memory, u32 width, u32 height, u32 stride)
        : m_memory(static_cast<u32 *>(memory)), m_width(width), m_height(height), m_stride(stride)
    {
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

    [[nodiscard]] inline auto row(u32 x, u32 y) const -> u32 *
    {
      return &m_memory[static_cast<usize>(y) * m_stride + x];
    }

    u32 *const m_memory;
    const u32 m_width;
    const u32 m_height;
    const u32 m_stride;
  };
} // namespace nos::base

namespace nos::base
{
  class FramebufferRGBX : public IFramebuffer
  {
    FramebufferRGBX(void *memory, u32 width, u32 height, u32 stride) : IFramebuffer(memory, width, height, stride)
    {
      m_scratch_row.resize(width);
    }

    friend class IFramebuffer;

    static constexpr auto pack(u8 b, u8 g, u8 r) -> u32
    {
      return (static_cast<u32>(b) << 16) | (static_cast<u32>(g) << 8) | (static_cast<u32>(r) << 0);
    }

public:
    using IFramebuffer::fill_pixels;
    using IFramebuffer::put_pixel;

    auto put_pixel(u32 x, u32 y, u8 b, u8 g, u8 r) -> void override
    {
      if (!contains(x, y))
        return;
      *row(x, y) = pack(b, g, r);
    }

    auto fill_pixels(u32 x, u32 y, u32 w, u32 h, u8 b, u8 g, u8 r) -> void override
    {
      if (!clip(x, y, w, h))
        return;
      const auto p = pack(b, g, r);
      for (u32 dy = 0; dy < h; dy++)
      {
        auto *const dst = row(x, y + dy);
        for (u32 dx = 0; dx < w; dx++)
          dst[dx] = p;
      }
    }

    auto put_pixels(u32 x, u32 y, const Pixel *pixels, u32 w, u32 h) -> void override
    {
      const auto src_stride = w;
      if (!pixels || !clip(x, y, w, h))
        return;

      for (u32 dy = 0; dy < h; dy++)
      {
        const auto *const src = &pixels[static_cast<usize>(dy) * src_stride];
        for (u32 dx = 0; dx < w; dx++)
          m_scratch_row[dx] = pack(src[dx].b, src[dx].g, src[dx].r);
        memcpy(row(x, y + dy), m_scratch_row.data(), w * sizeof(u32));
      }
    }

private:
    Vec<u32> m_scratch_row{};
  };

  class FramebufferBGRX : public IFramebuffer
  {
    FramebufferBGRX(void *memory, u32 width, u32 height, u32 stride) : IFramebuffer(memory, width, height, stride)
    {
    }

    friend class IFramebuffer;

    static constexpr auto pack(u8 b, u8 g, u8 r) -> u32
    {
      return (static_cast<u32>(r) << 16) | (static_cast<u32>(g) << 8) | (static_cast<u32>(b) << 0);
    }

public:
    using IFramebuffer::fill_pixels;
    using IFramebuffer::put_pixel;

    auto put_pixel(u32 x, u32 y, u8 b, u8 g, u8 r) -> void override
    {
      if (!contains(x, y))
        return;
      *row(x, y) = pack(b, g, r);
    }

    auto fill_pixels(u32 x, u32 y, u32 w, u32 h, u8 b, u8 g, u8 r) -> void override
    {
      if (!clip(x, y, w, h))
        return;
      const auto p = pack(b, g, r);
      for (u32 dy = 0; dy < h; dy++)
      {
        auto *const dst = row(x, y + dy);
        for (u32 dx = 0; dx < w; dx++)
          dst[dx] = p;
      }
    }

    auto put_pixels(u32 x, u32 y, const Pixel *pixels, u32 w, u32 h) -> void override
    {
      const auto src_stride = w;
      if (!pixels || !clip(x, y, w, h))
        return;

      for (u32 dy = 0; dy < h; dy++)
        memcpy(row(x, y + dy), &pixels[static_cast<usize>(dy) * src_stride], w * sizeof(Pixel));
    }
  };

  auto IFramebuffer::create_rgbx(void *memory, u32 width, u32 height, u32 stride) -> IFramebuffer *
  {
    return new FramebufferRGBX(memory, width, height, stride);
  }

  auto IFramebuffer::create_bgrx(void *memory, u32 width, u32 height, u32 stride) -> IFramebuffer *
  {
    return new FramebufferBGRX(memory, width, height, stride);
  }

  auto IFramebuffer::clear() -> void
  {
    fill_pixels(0, 0, m_width, m_height, 0, 0, 0);
  }

  auto IFramebuffer::put_pixel(u32 x, u32 y, const Pixel &p) -> void
  {
    put_pixel(x, y, p.b, p.g, p.r);
  }

  auto IFramebuffer::put_pix_image_topleft(u32 x, u32 y, const u8 *pix_image_buffer) -> void
  {
    if (!pix_image_buffer)
      return;
    u32 w{}, h{};
    memcpy(&w, &pix_image_buffer[0], sizeof(u32));
    memcpy(&h, &pix_image_buffer[4], sizeof(u32));
    put_pixels(x, y, reinterpret_cast<const Pixel *>(&pix_image_buffer[8]), w, h);
  }

  auto IFramebuffer::put_pix_image_center(u32 x, u32 y, const u8 *pix_image_buffer) -> void
  {
    if (!pix_image_buffer)
      return;
    u32 w{}, h{};
    memcpy(&w, &pix_image_buffer[0], sizeof(u32));
    memcpy(&h, &pix_image_buffer[4], sizeof(u32));
    put_pixels(x - w / 2, y - h / 2, reinterpret_cast<const Pixel *>(&pix_image_buffer[8]), w, h);
  }

  auto IFramebuffer::fill_pixels(u32 x, u32 y, u32 w, u32 h, const Pixel &p) -> void
  {
    fill_pixels(x, y, w, h, p.b, p.g, p.r);
  }
} // namespace nos::base
