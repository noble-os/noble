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

namespace nos::loader
{
  auto run(efi::Handle image) -> efi::EfiResult<>
  {

    return {};
  }
} // namespace nos::loader

using namespace nos::loader;

extern "C" auto EFIAPI efi_main(efi::Handle image_handle, efi::SystemTable *system_table) -> efi::EStatus
{
  auto result = run(image_handle);
  return efi::EStatus::Success; // disabled till I add auxid hooks impl result.is_ok() ? efi::EStatus::Success :
                                // result.unwrap_err();
}
