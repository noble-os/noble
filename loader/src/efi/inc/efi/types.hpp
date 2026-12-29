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

#if defined(__x86_64__)

#  define EFIAPI __attribute__((ms_abi))
#elif defined(__aarch64__)

#  define EFIAPI
#else
#  error "NobleOS only supports x86_64 (X64) and aarch64 (AA64) UEFI."
#endif

namespace nos::loader::efi
{

  using namespace au;
  using namespace au::literals;

  // An au::Guid does not say that threads may share it, and every constant in a header has to be of a type that does.
  struct AU_SEND("only has numbers") AU_SYNC("only has numbers, and const functions only read them") Guid final
  {
    au::Guid value;

    AU_IMPLICIT constexpr Guid(const au::Guid &guid) : value(guid)
    {
    }
  };

  using Size = usize;
  using Char16 = char16_t;
  using Handle = void *;
  using Event = void *;
  using LBA = Size;
  using TPL = Size;
  using VirtualAddress = Size;
  using PhysicalAddress = Size;

  inline constexpr Size ERROR_BIT = Size(1) << 63;

  enum class EStatus : Size
  {
    Success = 0,

    WarnUnknownGlyph = 1,
    WarnDeleteFailure = 2,
    WarnWriteFailure = 3,
    WarnBufferTooSmall = 4,
    WarnStaleData = 5,
    WarnFileSystem = 6,
    WarnResetRequired = 7,

    LoadError = ERROR_BIT | 1,
    InvalidParameter = ERROR_BIT | 2,
    Unsupported = ERROR_BIT | 3,
    BadBufferSize = ERROR_BIT | 4,
    BufferTooSmall = ERROR_BIT | 5,
    NotReady = ERROR_BIT | 6,
    DeviceError = ERROR_BIT | 7,
    WriteProtected = ERROR_BIT | 8,
    OutOfResources = ERROR_BIT | 9,
    VolumeCorrupted = ERROR_BIT | 10,
    VolumeFull = ERROR_BIT | 11,
    NoMedia = ERROR_BIT | 12,
    MediaChanged = ERROR_BIT | 13,
    NotFound = ERROR_BIT | 14,
    AccessDenied = ERROR_BIT | 15,
    NoResponse = ERROR_BIT | 16,
    NoMapping = ERROR_BIT | 17,
    Timeout = ERROR_BIT | 18,
    NotStarted = ERROR_BIT | 19,
    AlreadyStarted = ERROR_BIT | 20,
    Aborted = ERROR_BIT | 21,
    IcmpError = ERROR_BIT | 22,
    TftpError = ERROR_BIT | 23,
    ProtocolError = ERROR_BIT | 24,
    IncompatibleVersion = ERROR_BIT | 25,
    SecurityViolation = ERROR_BIT | 26,
    CrcError = ERROR_BIT | 27,
    EndOfMedia = ERROR_BIT | 28,
    EndOfFile = ERROR_BIT | 31,
    InvalidLanguage = ERROR_BIT | 32,
    CompromisedData = ERROR_BIT | 33,
    IpAddressConflict = ERROR_BIT | 34,
    HttpError = ERROR_BIT | 35,
  };

  constexpr auto is_error(EStatus status) -> bool
  {
    return (static_cast<Size>(status) & ERROR_BIT) != 0;
  }

  constexpr auto is_warning(EStatus status) -> bool
  {
    return status != EStatus::Success && !is_error(status);
  }

  template<typename T = void> using EfiResult = ResultT<T, EStatus>;

  constexpr auto check(EStatus status) -> EfiResult<>
  {
    if (is_error(status))
      return fail(status);
    return {};
  }

  constexpr auto to_string(EStatus status) -> const char *
  {
    switch (status)
    {
    case EStatus::Success:
      return "SUCCESS";

    case EStatus::WarnUnknownGlyph:
      return "WARN UNKNOWN GLYPH";
    case EStatus::WarnDeleteFailure:
      return "WARN DELETE FAILURE";
    case EStatus::WarnWriteFailure:
      return "WARN WRITE FAILURE";
    case EStatus::WarnBufferTooSmall:
      return "WARN BUFFER TOO SMALL";
    case EStatus::WarnStaleData:
      return "WARN STALE DATA";
    case EStatus::WarnFileSystem:
      return "WARN FILE SYSTEM";
    case EStatus::WarnResetRequired:
      return "WARN RESET REQUIRED";

    case EStatus::LoadError:
      return "LOAD ERROR";
    case EStatus::InvalidParameter:
      return "INVALID PARAMETER";
    case EStatus::Unsupported:
      return "UNSUPPORTED";
    case EStatus::BadBufferSize:
      return "BAD BUFFER SIZE";
    case EStatus::BufferTooSmall:
      return "BUFFER TOO SMALL";
    case EStatus::NotReady:
      return "NOT READY";
    case EStatus::DeviceError:
      return "DEVICE ERROR";
    case EStatus::WriteProtected:
      return "WRITE PROTECTED";
    case EStatus::OutOfResources:
      return "OUT OF RESOURCES";
    case EStatus::VolumeCorrupted:
      return "VOLUME CORRUPTED";
    case EStatus::VolumeFull:
      return "VOLUME FULL";
    case EStatus::NoMedia:
      return "NO MEDIA";
    case EStatus::MediaChanged:
      return "MEDIA CHANGED";
    case EStatus::NotFound:
      return "NOT FOUND";
    case EStatus::AccessDenied:
      return "ACCESS DENIED";
    case EStatus::NoResponse:
      return "NO RESPONSE";
    case EStatus::NoMapping:
      return "NO MAPPING";
    case EStatus::Timeout:
      return "TIMEOUT";
    case EStatus::NotStarted:
      return "NOT STARTED";
    case EStatus::AlreadyStarted:
      return "ALREADY STARTED";
    case EStatus::Aborted:
      return "ABORTED";
    case EStatus::IcmpError:
      return "ICMP ERROR";
    case EStatus::TftpError:
      return "TFTP ERROR";
    case EStatus::ProtocolError:
      return "PROTOCOL ERROR";
    case EStatus::IncompatibleVersion:
      return "INCOMPATIBLE VERSION";
    case EStatus::SecurityViolation:
      return "SECURITY VIOLATION";
    case EStatus::CrcError:
      return "CRC ERROR";
    case EStatus::EndOfMedia:
      return "END OF MEDIA";
    case EStatus::EndOfFile:
      return "END OF FILE";
    case EStatus::InvalidLanguage:
      return "INVALID LANGUAGE";
    case EStatus::CompromisedData:
      return "COMPROMISED DATA";
    case EStatus::IpAddressConflict:
      return "IP ADDRESS CONFLICT";
    case EStatus::HttpError:
      return "HTTP ERROR";
    }
    return "UNKNOWN";
  }

  struct TableHeader
  {
    u64 signature;
    u32 revision;
    u32 header_size;
    u32 crc32;
    u32 reserved;
  };

  inline constexpr u8 TIME_ADJUST_DAYLIGHT = 0x01;
  inline constexpr u8 TIME_IN_DAYLIGHT = 0x02;
  inline constexpr i16 UNSPECIFIED_TIMEZONE = 0x07FF;

  struct Time
  {
    u16 year;
    u8 month;
    u8 day;
    u8 hour;
    u8 minute;
    u8 second;
    u8 pad1;
    u32 nanosecond;
    i16 time_zone;
    u8 daylight;
    u8 pad2;
  };

  struct TimeCapabilities
  {
    u32 resolution;
    u32 accuracy;
    bool sets_to_zero;
  };

  enum class EMemoryType : u32
  {
    ReservedMemoryType,
    LoaderCode,
    LoaderData,
    BootServicesCode,
    BootServicesData,
    RuntimeServicesCode,
    RuntimeServicesData,
    ConventionalMemory,
    UnusableMemory,
    ACPIReclaimMemory,
    ACPIMemoryNVS,
    MemoryMappedIO,
    MemoryMappedIOPortSpace,
    PalCode,
    PersistentMemory,
    UnacceptedMemoryType,
    MaxMemoryType
  };

  enum class EAllocateType : u32
  {
    AllocateAnyPages,
    AllocateMaxAddress,
    AllocateAddress,
    MaxAllocateType
  };

  inline constexpr Size PAGE_SIZE = 4096;
  inline constexpr Size PAGE_SHIFT = 12;

  constexpr auto size_to_pages(Size size) -> Size
  {
    return (size + PAGE_SIZE - 1) >> PAGE_SHIFT;
  }

  inline constexpr u64 MEMORY_UC = 0x0000000000000001ULL;
  inline constexpr u64 MEMORY_WC = 0x0000000000000002ULL;
  inline constexpr u64 MEMORY_WT = 0x0000000000000004ULL;
  inline constexpr u64 MEMORY_WB = 0x0000000000000008ULL;
  inline constexpr u64 MEMORY_UCE = 0x0000000000000010ULL;
  inline constexpr u64 MEMORY_WP = 0x0000000000001000ULL;
  inline constexpr u64 MEMORY_RP = 0x0000000000002000ULL;
  inline constexpr u64 MEMORY_XP = 0x0000000000004000ULL;
  inline constexpr u64 MEMORY_NV = 0x0000000000008000ULL;
  inline constexpr u64 MEMORY_MORE_RELIABLE = 0x0000000000010000ULL;
  inline constexpr u64 MEMORY_RO = 0x0000000000020000ULL;
  inline constexpr u64 MEMORY_SP = 0x0000000000040000ULL;
  inline constexpr u64 MEMORY_CPU_CRYPTO = 0x0000000000080000ULL;
  inline constexpr u64 MEMORY_RUNTIME = 0x8000000000000000ULL;

  inline constexpr u32 MEMORY_DESCRIPTOR_VERSION = 1;

  struct MemoryDescriptor
  {
    EMemoryType type;
    PhysicalAddress physical_start;
    VirtualAddress virtual_start;
    u64 number_of_pages;
    u64 attribute;
  };

  AU_NEEDS_TRUSTED("descriptor and the next one are in the memory map, and descriptor_size came with that map")

  inline auto next_memory_descriptor(MemoryDescriptor *descriptor, Size descriptor_size) -> MemoryDescriptor *
  {
    // SAFETY: the caller promises that there is a next one, which is descriptor_size bytes further.
    AU_UNSAFE
    return reinterpret_cast<MemoryDescriptor *>(reinterpret_cast<u8 *>(descriptor) + descriptor_size);
  }

  static_assert(sizeof(Guid) == 16);
  static_assert(sizeof(TableHeader) == 24);
  static_assert(sizeof(Time) == 16);
  static_assert(sizeof(MemoryDescriptor) == 40);

} // namespace nos::loader::efi
