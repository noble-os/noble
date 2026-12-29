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
#include <efi/efi.hpp>

#include <span>

namespace nos::loader::efi
{
  // A handle that the firmware gave out, so that it can be asked what the device has.
  class AU_TRUSTED("the handle is only given back to the firmware, which owns what it leads to") Device final
  {
public:
    AU_NEEDS_TRUSTED("handle came from the firmware")

    explicit Device(Handle handle) : m_handle(handle)
    {
    }

    // The interface that the device has for the protocol P, which belongs to the firmware. Never null.
    template<typename P> [[nodiscard]] auto find() const -> EfiResult<P * AU_IN(static)>
    {
      void *found{};
      // SAFETY: the firmware knows the handle, and writes one pointer.
      AU_UNSAFE
      {
        if (g_bs == nullptr)
          return fail(EStatus::Unsupported);
        AU_TRY_DISCARD(check(g_bs->handle_protocol(m_handle, &P::GUID, &found)));
      }
      if (found == nullptr)
        return fail(EStatus::InvalidParameter);
      // SAFETY: what the firmware has under the GUID of P is a P.
      AU_UNSAFE return static_cast<P *>(found);
    }

private:
    Handle m_handle;
  };

  // All devices that have the protocol P.
  template<typename P> [[nodiscard]] auto find_devices() -> EfiResult<Vec<Device>>
  {
    Vec<Device> devices;
    // SAFETY: the firmware writes a new buffer and how many handles are in it. It is freed after the last use.
    AU_UNSAFE
    {
      if (g_bs == nullptr)
        return fail(EStatus::Unsupported);
      Size count{};
      Handle *handles{};
      AU_TRY_DISCARD(
          check(g_bs->locate_handle_buffer(ELocateSearchType::ByProtocol, &P::GUID, nullptr, &count, &handles)));
      for (Size i = 0; i < count; ++i)
        devices.push_back(Device(handles[i]));
      g_bs->free_pool(static_cast<void *>(handles));
    }
    return devices;
  }
} // namespace nos::loader::efi
