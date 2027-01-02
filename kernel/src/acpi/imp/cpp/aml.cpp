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

#include <aml.hpp>

#include <auxid/macros.hpp>
#include <host.hpp>

#include <uacpi/namespace.h>
#include <uacpi/uacpi.h>

namespace nos::xt::acpi
{
  namespace
  {
    auto check(uacpi_status status) -> ResultT<void, EAmlError>
    {
      if (status == UACPI_STATUS_OK)
        return {};
      if (status == UACPI_STATUS_OUT_OF_MEMORY)
        return fail(EAmlError::NoMemory);
      if (status == UACPI_STATUS_NOT_FOUND)
        return fail(EAmlError::NotFound);
      if (status == UACPI_STATUS_TYPE_MISMATCH)
        return fail(EAmlError::WrongType);
      return fail(EAmlError::Failed);
    }

    AU_TRUSTED("only device_count() gives it to uACPI, with a pointer to a u64")

    auto count_device(void *count, uacpi_namespace_node *, uacpi_u32) -> uacpi_iteration_decision
    {
      ++*static_cast<u64 *>(count);
      return UACPI_ITERATION_DECISION_CONTINUE;
    }
  } // namespace

  auto start_aml(u64 rsdp, MapMemory map_memory) -> ResultT<void, EAmlError>
  {
    set_host(rsdp, map_memory);
    // SAFETY: the caller promises that the tables are there, and that this is the first time. uACPI has its host now.
    AU_UNSAFE
    {
      AU_TRY_DISCARD(check(uacpi_initialize(0)));
      AU_TRY_DISCARD(check(uacpi_namespace_load()));
      return check(uacpi_namespace_initialize());
    }
  }

  auto evaluate_integer(AU_NULL_TERMINATED const char *path) -> ResultT<u64, EAmlError>
  {
    uacpi_u64 value = 0;
    // SAFETY: the path ends with a zero. If uACPI is not ready, it only gives an error.
    AU_UNSAFE AU_TRY_DISCARD(check(uacpi_eval_simple_integer(nullptr, path, &value)));
    return u64{value};
  }

  auto device_count() -> u64
  {
    u64 count = 0;
    // SAFETY: the callback gets the count, and is only used during the call. If uACPI is not ready, there is no root.
    AU_UNSAFE
    {
      if (uacpi_get_current_init_level() >= UACPI_INIT_LEVEL_NAMESPACE_LOADED)
        uacpi_namespace_for_each_child(uacpi_namespace_root(), count_device, nullptr, UACPI_OBJECT_DEVICE_BIT,
                                       UACPI_MAX_DEPTH_ANY, &count);
    }
    return count;
  }
} // namespace nos::xt::acpi
