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

#include <efi/types.hpp>

namespace nos::loader::efi
{

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to") RngProtocol
  {
    static constexpr Guid GUID = "3152bca5-eade-433d-862e-c01cdc291f44"_guid;

    EStatus(EFIAPI *get_info)(RngProtocol *self, Size *algorithm_list_size, Guid *algorithm_list);

    EStatus(EFIAPI *get_rng)(RngProtocol *self, const Guid *algorithm, Size value_length, u8 *value);
  };

  static_assert(sizeof(RngProtocol) == 16);

} // namespace nos::loader::efi
