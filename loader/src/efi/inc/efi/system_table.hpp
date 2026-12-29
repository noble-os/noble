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

#include <efi/protocol/device_path.hpp>
#include <efi/protocol/simple_text.hpp>
#include <efi/types.hpp>

namespace nos::loader::efi
{

  inline constexpr TPL TPL_APPLICATION = 4;
  inline constexpr TPL TPL_CALLBACK = 8;
  inline constexpr TPL TPL_NOTIFY = 16;
  inline constexpr TPL TPL_HIGH_LEVEL = 31;

  inline constexpr u32 EVT_TIMER = 0x80000000;
  inline constexpr u32 EVT_RUNTIME = 0x40000000;
  inline constexpr u32 EVT_NOTIFY_WAIT = 0x00000100;
  inline constexpr u32 EVT_NOTIFY_SIGNAL = 0x00000200;
  inline constexpr u32 EVT_SIGNAL_EXIT_BOOT_SERVICES = 0x00000201;
  inline constexpr u32 EVT_SIGNAL_VIRTUAL_ADDRESS_CHANGE = 0x60000202;

  enum class ETimerDelay : u32
  {
    TimerCancel,
    TimerPeriodic,
    TimerRelative
  };

  enum class EInterfaceType : u32
  {
    NativeInterface
  };

  enum class ELocateSearchType : u32
  {
    AllHandles,
    ByRegisterNotify,
    ByProtocol
  };

  inline constexpr u32 OPEN_PROTOCOL_BY_HANDLE_PROTOCOL = 0x00000001;
  inline constexpr u32 OPEN_PROTOCOL_GET_PROTOCOL = 0x00000002;
  inline constexpr u32 OPEN_PROTOCOL_TEST_PROTOCOL = 0x00000004;
  inline constexpr u32 OPEN_PROTOCOL_BY_CHILD_CONTROLLER = 0x00000008;
  inline constexpr u32 OPEN_PROTOCOL_BY_DRIVER = 0x00000010;
  inline constexpr u32 OPEN_PROTOCOL_EXCLUSIVE = 0x00000020;

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to")
      OpenProtocolInformationEntry
  {
    Handle agent_handle;
    Handle controller_handle;
    u32 attributes;
    u32 open_count;
  };

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to") BootServices
  {
    static constexpr u64 SIGNATURE = 0x56524553544f4f42ULL;

    using EventNotify = void(EFIAPI *)(Event event, void *context);

    TableHeader hdr;

    TPL(EFIAPI *raise_tpl)(TPL new_tpl);
    void(EFIAPI *restore_tpl)(TPL old_tpl);

    EStatus(EFIAPI *allocate_pages)(EAllocateType type, EMemoryType memory_type, Size pages, PhysicalAddress *memory);
    EStatus(EFIAPI *free_pages)(PhysicalAddress memory, Size pages);
    EStatus(EFIAPI *get_memory_map)(Size *memory_map_size, MemoryDescriptor *memory_map, Size *map_key,
                                    Size *descriptor_size, u32 *descriptor_version);
    EStatus(EFIAPI *allocate_pool)(EMemoryType pool_type, Size size, void **buffer);
    EStatus(EFIAPI *free_pool)(void *buffer);

    EStatus(EFIAPI *create_event)(u32 type, TPL notify_tpl, EventNotify notify_function, void *notify_context,
                                  Event *event);
    EStatus(EFIAPI *set_timer)(Event event, ETimerDelay type, u64 trigger_time);
    EStatus(EFIAPI *wait_for_event)(Size number_of_events, Event *event, Size *index);
    EStatus(EFIAPI *signal_event)(Event event);
    EStatus(EFIAPI *close_event)(Event event);
    EStatus(EFIAPI *check_event)(Event event);

    EStatus(EFIAPI *install_protocol_interface)(Handle *handle, const Guid *protocol, EInterfaceType interface_type,
                                                void *interface);
    EStatus(EFIAPI *reinstall_protocol_interface)(Handle handle, const Guid *protocol, void *old_interface,
                                                  void *new_interface);
    EStatus(EFIAPI *uninstall_protocol_interface)(Handle handle, const Guid *protocol, void *interface);
    EStatus(EFIAPI *handle_protocol)(Handle handle, const Guid *protocol, void **interface);
    void *reserved;
    EStatus(EFIAPI *register_protocol_notify)(const Guid *protocol, Event event, void **registration);
    EStatus(EFIAPI *locate_handle)(ELocateSearchType search_type, const Guid *protocol, void *search_key,
                                   Size *buffer_size, Handle *buffer);
    EStatus(EFIAPI *locate_device_path)(const Guid *protocol, DevicePathProtocol **device_path, Handle *device);
    EStatus(EFIAPI *install_configuration_table)(const Guid *guid, void *table);

    EStatus(EFIAPI *load_image)(bool boot_policy, Handle parent_image_handle, DevicePathProtocol *device_path,
                                void *source_buffer, Size source_size, Handle *image_handle);
    EStatus(EFIAPI *start_image)(Handle image_handle, Size *exit_data_size, Char16 **exit_data);
    EStatus(EFIAPI *exit)(Handle image_handle, EStatus exit_status, Size exit_data_size, Char16 *exit_data);
    EStatus(EFIAPI *unload_image)(Handle image_handle);
    EStatus(EFIAPI *exit_boot_services)(Handle image_handle, Size map_key);

    EStatus(EFIAPI *get_next_monotonic_count)(u64 *count);
    EStatus(EFIAPI *stall)(Size microseconds);
    EStatus(EFIAPI *set_watchdog_timer)(Size timeout, u64 watchdog_code, Size data_size, const Char16 *watchdog_data);

    EStatus(EFIAPI *connect_controller)(Handle controller_handle, Handle *driver_image_handle,
                                        DevicePathProtocol *remaining_device_path, bool recursive);
    EStatus(EFIAPI *disconnect_controller)(Handle controller_handle, Handle driver_image_handle, Handle child_handle);

    EStatus(EFIAPI *open_protocol)(Handle handle, const Guid *protocol, void **interface, Handle agent_handle,
                                   Handle controller_handle, u32 attributes);
    EStatus(EFIAPI *close_protocol)(Handle handle, const Guid *protocol, Handle agent_handle, Handle controller_handle);
    EStatus(EFIAPI *open_protocol_information)(Handle handle, const Guid *protocol,
                                               OpenProtocolInformationEntry **entry_buffer, Size *entry_count);

    EStatus(EFIAPI *protocols_per_handle)(Handle handle, Guid ***protocol_buffer, Size *protocol_buffer_count);
    EStatus(EFIAPI *locate_handle_buffer)(ELocateSearchType search_type, const Guid *protocol, void *search_key,
                                          Size *no_handles, Handle **buffer);
    EStatus(EFIAPI *locate_protocol)(const Guid *protocol, void *registration, void **interface);
    EStatus(EFIAPI *install_multiple_protocol_interfaces)(Handle *handle, ...);
    EStatus(EFIAPI *uninstall_multiple_protocol_interfaces)(Handle handle, ...);

    EStatus(EFIAPI *calculate_crc32)(const void *data, Size data_size, u32 *crc32);

    void(EFIAPI *copy_mem)(void *destination, const void *source, Size length);
    void(EFIAPI *set_mem)(void *buffer, Size size, u8 value);
    EStatus(EFIAPI *create_event_ex)(u32 type, TPL notify_tpl, EventNotify notify_function, const void *notify_context,
                                     const Guid *event_group, Event *event);
  };

  enum class EResetType : u32
  {
    ResetCold,
    ResetWarm,
    ResetShutdown,
    ResetPlatformSpecific
  };

  inline constexpr u32 VARIABLE_NON_VOLATILE = 0x00000001;
  inline constexpr u32 VARIABLE_BOOTSERVICE_ACCESS = 0x00000002;
  inline constexpr u32 VARIABLE_RUNTIME_ACCESS = 0x00000004;
  inline constexpr u32 VARIABLE_HARDWARE_ERROR_RECORD = 0x00000008;
  inline constexpr u32 VARIABLE_TIME_BASED_AUTHENTICATED_WRITE_ACCESS = 0x00000020;
  inline constexpr u32 VARIABLE_APPEND_WRITE = 0x00000040;

  inline constexpr Guid GLOBAL_VARIABLE_GUID = "8be4df61-93ca-11d2-aa0d-00e098032b8c"_guid;

  inline constexpr Size OPTIONAL_PTR = 0x00000001;

  struct CapsuleHeader
  {
    Guid capsule_guid;
    u32 header_size;
    u32 flags;
    u32 capsule_image_size;
  };

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to") RuntimeServices
  {
    static constexpr u64 SIGNATURE = 0x56524553544e5552ULL;

    TableHeader hdr;

    EStatus(EFIAPI *get_time)(Time *time, TimeCapabilities *capabilities);
    EStatus(EFIAPI *set_time)(const Time *time);
    EStatus(EFIAPI *get_wakeup_time)(bool *enabled, bool *pending, Time *time);
    EStatus(EFIAPI *set_wakeup_time)(bool enable, const Time *time);

    EStatus(EFIAPI *set_virtual_address_map)(Size memory_map_size, Size descriptor_size, u32 descriptor_version,
                                             MemoryDescriptor *virtual_map);
    EStatus(EFIAPI *convert_pointer)(Size debug_disposition, void **address);

    EStatus(EFIAPI *get_variable)(const Char16 *variable_name, const Guid *vendor_guid, u32 *attributes,
                                  Size *data_size, void *data);
    EStatus(EFIAPI *get_next_variable_name)(Size *variable_name_size, Char16 *variable_name, Guid *vendor_guid);
    EStatus(EFIAPI *set_variable)(const Char16 *variable_name, const Guid *vendor_guid, u32 attributes, Size data_size,
                                  const void *data);

    EStatus(EFIAPI *get_next_high_monotonic_count)(u32 *high_count);
    void(EFIAPI *reset_system)(EResetType reset_type, EStatus reset_status, Size data_size, const void *reset_data);

    EStatus(EFIAPI *update_capsule)(CapsuleHeader **capsule_header_array, Size capsule_count,
                                    PhysicalAddress scatter_gather_list);
    EStatus(EFIAPI *query_capsule_capabilities)(CapsuleHeader **capsule_header_array, Size capsule_count,
                                                u64 *maximum_capsule_size, EResetType *reset_type);

    EStatus(EFIAPI *query_variable_info)(u32 attributes, u64 *maximum_variable_storage_size,
                                         u64 *remaining_variable_storage_size, u64 *maximum_variable_size);
  };

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to")
      ConfigurationTable
  {
    Guid vendor_guid;
    void *vendor_table;
  };

  inline constexpr Guid ACPI_20_TABLE_GUID = "8868e871-e4f1-11d3-bc22-0080c73c8881"_guid;

  inline constexpr Guid ACPI_TABLE_GUID = "eb9d2d30-2d88-11d3-9a16-0090273fc14d"_guid;
  inline constexpr Guid SMBIOS_TABLE_GUID = "eb9d2d31-2d88-11d3-9a16-0090273fc14d"_guid;
  inline constexpr Guid SMBIOS3_TABLE_GUID = "f2fd1544-9794-4a2c-992e-e5bbcf20e394"_guid;

  inline constexpr Guid DEVICE_TREE_GUID = "b1b621d5-f19c-41a5-830b-d9152c69aae0"_guid;

  constexpr auto specification_revision_major(u32 revision) -> u32
  {
    return revision >> 16;
  }

  constexpr auto specification_revision_minor(u32 revision) -> u32
  {
    return revision & 0xffff;
  }

  struct AU_TRUSTED("laid out by the UEFI specification. The firmware owns what the pointers lead to") SystemTable
  {
    static constexpr u64 SIGNATURE = 0x5453595320494249ULL;

    using ImageEntryPoint = EStatus(EFIAPI *)(Handle image_handle, SystemTable *system_table);

    TableHeader hdr;
    Char16 *firmware_vendor;
    u32 firmware_revision;
    Handle console_in_handle;
    SimpleTextInputProtocol *con_in;
    Handle console_out_handle;
    SimpleTextOutputProtocol *con_out;
    Handle standard_error_handle;
    SimpleTextOutputProtocol *std_err;
    RuntimeServices *runtime_services;
    BootServices *boot_services;
    Size number_of_table_entries;
    ConfigurationTable *configuration_table;
  };

  static_assert(sizeof(BootServices) == 376);
  static_assert(sizeof(RuntimeServices) == 136);
  static_assert(sizeof(SystemTable) == 120);
  static_assert(sizeof(ConfigurationTable) == 24);

} // namespace nos::loader::efi
