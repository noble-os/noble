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

#include <fs.hpp>
#include <base/pe.hpp>
#include <auxid/macros.hpp>
#include <base/print.hpp>
#include <base/framebuffer.hpp>
#include <cpu-check.hpp>

namespace nos::loader
{
  struct Framebuffer
  {
    efi::GraphicsOutputProtocol *gop{};
    nos::base::IFramebuffer *fb{};
  };

  auto find_linear_fb_gop() -> efi::GraphicsOutputProtocol *
  {
    efi::GraphicsOutputProtocol *result = nullptr;

    static const auto has_linear_fb = [](efi::GraphicsOutputProtocol *gop) -> bool {
      if (!gop || !gop->mode || !gop->mode->info || gop->mode->frame_buffer_base == 0)
        return false;
      const auto format = gop->mode->info->pixel_format;
      return format == efi::EGraphicsPixelFormat::PixelRedGreenBlueReserved8BitPerColor ||
             format == efi::EGraphicsPixelFormat::PixelBlueGreenRedReserved8BitPerColor;
    };

    auto s = efi::g_bs->handle_protocol(efi::g_st->console_out_handle, &efi::GraphicsOutputProtocol::GUID,
                                        (void **) &result);
    if (!efi::is_error(s) && has_linear_fb(result))
      return result;

    efi::Size count = 0;
    efi::Handle *handles = nullptr;
    s = efi::g_bs->locate_handle_buffer(efi::ELocateSearchType::ByProtocol, &efi::GraphicsOutputProtocol::GUID, nullptr,
                                        &count, &handles);
    if (efi::is_error(s))
      return result;

    result = nullptr;

    for (efi::Size i = 0; i < count && !result; ++i)
    {
      void *dev_path = nullptr;
      if (efi::is_error(efi::g_bs->handle_protocol(handles[i], &efi::DevicePathProtocol::GUID, &dev_path)))
        continue;

      if (efi::is_error(efi::g_bs->handle_protocol(handles[i], &efi::GraphicsOutputProtocol::GUID, (void **) &result)))
        continue;

      if (!has_linear_fb(result))
      {
        result = nullptr;
        continue;
      }
    }

    efi::g_bs->free_pool(handles);

    return result;
  }

  auto get_framebuffer() -> Framebuffer
  {
    const auto gop = find_linear_fb_gop();
    if (!gop)
      return {};

    const auto *const info = gop->mode->info;
    auto *const memory = reinterpret_cast<void *>(gop->mode->frame_buffer_base);
    const auto width = info->horizontal_resolution;
    const auto height = info->vertical_resolution;
    const auto stride = info->pixels_per_scan_line;

    if (info->pixel_format == efi::EGraphicsPixelFormat::PixelRedGreenBlueReserved8BitPerColor)
      return {gop, nos::base::IFramebuffer::create_rgbx(memory, width, height, stride)};
    return {gop, nos::base::IFramebuffer::create_bgrx(memory, width, height, stride)};
  }

#if LOADER_ARCH_ARM64
  constexpr u16 PE_MACHINE = base::pe::MACHINE_ARM64;
#else
  constexpr u16 PE_MACHINE = base::pe::MACHINE_AMD64;
#endif

  // The headers of a PE file whose headers and sections are known to lie inside both the file and the image.
  struct PeHeaders
  {
    const base::pe::NtHeaders64 *nt{};
    const base::pe::SectionHeader *sections{};
  };

  auto section_copy_size(const base::pe::SectionHeader &section) -> u32
  {
    return (section.raw_size > section.virtual_size) ? section.virtual_size : section.raw_size;
  }

  auto parse_pe(const u8 *pe_data, u64 pe_size) -> efi::EfiResult<PeHeaders>
  {
    if (pe_size < sizeof(base::pe::DosHeader))
      return fail(efi::EStatus::CompromisedData);
    const auto dos = (const base::pe::DosHeader *) pe_data;
    if (dos->magic != base::pe::DOS_MAGIC || u64{dos->nt_offset} + sizeof(base::pe::NtHeaders64) > pe_size)
      return fail(efi::EStatus::CompromisedData);

    const auto nt = (const base::pe::NtHeaders64 *) (pe_data + dos->nt_offset);
    if (nt->signature != base::pe::NT_SIGNATURE)
      return fail(efi::EStatus::CompromisedData);
    if (nt->file.machine != PE_MACHINE || nt->optional.magic != base::pe::OPTIONAL_MAGIC_PE32_PLUS ||
        nt->optional.section_alignment > efi::PAGE_SIZE)
      return fail(efi::EStatus::Unsupported);

    const auto &optional = nt->optional;
    if (nt->file.optional_header_size < sizeof(base::pe::OptionalHeader64) || optional.headers_size > pe_size ||
        optional.headers_size > optional.image_size || optional.entry_point == 0 ||
        optional.entry_point >= optional.image_size)
      return fail(efi::EStatus::CompromisedData);

    const auto sections_offset =
        u64{dos->nt_offset} + offsetof(base::pe::NtHeaders64, optional) + nt->file.optional_header_size;
    if (sections_offset + u64{nt->file.section_count} * sizeof(base::pe::SectionHeader) > pe_size)
      return fail(efi::EStatus::CompromisedData);

    const auto sections = (const base::pe::SectionHeader *) (pe_data + sections_offset);
    for (u16 i = 0; i < nt->file.section_count; i++)
    {
      const auto &s = sections[i];
      const auto copy_size = section_copy_size(s);
      if (u64{s.virtual_address} + s.virtual_size > optional.image_size ||
          (copy_size != 0 && u64{s.raw_offset} + copy_size > pe_size))
        return fail(efi::EStatus::CompromisedData);
    }

    return PeHeaders{nt, sections};
  }

  auto relocate_pe(u64 base_addr, const base::pe::NtHeaders64 &nt) -> efi::EStatus
  {
    const u64 image_size = nt.optional.image_size;
    const u64 delta = base_addr - nt.optional.image_base; // may wrap around
    if (delta == 0)
      return efi::EStatus::Success;
    if ((nt.file.characteristics & base::pe::FILE_RELOCATIONS_STRIPPED) != 0)
      return efi::EStatus::Unsupported;
    if (nt.optional.directory_count <= base::pe::DIRECTORY_BASE_RELOCATION)
      return efi::EStatus::Success;

    const auto dir = nt.optional.directories[base::pe::DIRECTORY_BASE_RELOCATION];
    if (u64{dir.virtual_address} + dir.size > image_size)
      return efi::EStatus::CompromisedData;

    for (u64 offset = 0; offset < dir.size;)
    {
      base::pe::RelocationBlock block;
      if (dir.size - offset < sizeof(block))
        return efi::EStatus::CompromisedData;
      const u64 block_addr = base_addr + dir.virtual_address + offset;
      memcpy(&block, (const void *) block_addr, sizeof(block));
      if (block.block_size < sizeof(block) || block.block_size > dir.size - offset)
        return efi::EStatus::CompromisedData;

      const auto entries = (const u16 *) (block_addr + sizeof(block));
      const auto count = (block.block_size - sizeof(block)) / sizeof(u16);
      for (u64 i = 0; i < count; i++)
      {
        const u32 type = entries[i] >> 12;
        if (type == base::pe::RELOCATION_ABSOLUTE)
          continue;
        if (type != base::pe::RELOCATION_DIR64)
          return efi::EStatus::Unsupported;

        u64 value;
        const u64 target = u64{block.page_rva} + (entries[i] & 0xfff);
        if (target + sizeof(value) > image_size)
          return efi::EStatus::CompromisedData;
        memcpy(&value, (const void *) (base_addr + target), sizeof(value));
        value += delta;
        memcpy((void *) (base_addr + target), &value, sizeof(value));
      }

      offset += block.block_size;
    }

    return efi::EStatus::Success;
  }

  // Makes code that was written through the data cache visible to instruction fetches.
  auto sync_instruction_cache([[maybe_unused]] u64 start, [[maybe_unused]] u64 size) -> void
  {
#if LOADER_ARCH_ARM64
    u64 ctr;
    __asm__ volatile("mrs %0, ctr_el0" : "=r"(ctr));
    const u64 dcache_line = u64{4} << ((ctr >> 16) & 0xf);
    const u64 icache_line = u64{4} << (ctr & 0xf);
    const u64 end = start + size;

    for (u64 addr = start & ~(dcache_line - 1); addr < end; addr += dcache_line)
      __asm__ volatile("dc cvau, %0" : : "r"(addr) : "memory");
    __asm__ volatile("dsb ish" : : : "memory");
    for (u64 addr = start & ~(icache_line - 1); addr < end; addr += icache_line)
      __asm__ volatile("ic ivau, %0" : : "r"(addr) : "memory");
    __asm__ volatile("dsb ish\n\tisb" : : : "memory");
#endif
  }

  auto load_pe(const u8 *pe_data, u64 pe_size) -> efi::EfiResult<void *>
  {
    AU_TRY_VAR(headers, parse_pe(pe_data, pe_size));
    const auto &nt = *headers.nt;
    const auto page_count = efi::size_to_pages(nt.optional.image_size);

    efi::PhysicalAddress base_addr{};
    AU_TRY_DISCARD(efi::check(efi::g_bs->allocate_pages(efi::EAllocateType::AllocateAnyPages,
                                                        efi::EMemoryType::LoaderCode, page_count, &base_addr)));

    memset((void *) base_addr, 0, nt.optional.image_size);
    memcpy((void *) base_addr, pe_data, nt.optional.headers_size);

    // Discardable sections are copied too: .reloc is one of them.
    for (u16 i = 0; i < nt.file.section_count; i++)
    {
      const auto &s = headers.sections[i];
      memcpy((void *) (base_addr + s.virtual_address), pe_data + s.raw_offset, section_copy_size(s));
    }

    if (const auto status = relocate_pe(base_addr, nt); efi::is_error(status))
    {
      efi::g_bs->free_pages(base_addr, page_count);
      return fail(status);
    }

    sync_instruction_cache(base_addr, nt.optional.image_size);

    return (void *) (base_addr + nt.optional.entry_point);
  }

  auto start_xt_loader() -> efi::EfiResult<>
  {
    AU_TRY_VAR(xt_loader_file, fs::find_file_on_image_volume(u"\\EFI\\NOBLE\\xtloader"));
    AU_TRY_VAR(xt_loader_data, fs::read_file(xt_loader_file));
    xt_loader_file->close(xt_loader_file);

    AU_TRY_VAR(entry_point, load_pe(xt_loader_data.data(), xt_loader_data.size()));

    ((void(__cdecl *)())(entry_point))();

    return {};
  }

  auto run() -> efi::EfiResult<>
  {
    efi::g_st->con_out->clear_screen(efi::g_st->con_out);

    {
      const auto result = check_cpu();
      if (result.is_err())
        panic(result.err().c_str());
    }

    const auto [gop, fb] = get_framebuffer();
    if (!gop)
      panic("failed to find a suitable GOP.");

    AU_TRY_VAR(noble_icon_file, fs::find_file_on_image_volume(u"\\EFI\\NOBLE\\noble-logo-mark.pix"));
    AU_TRY_VAR(noble_icon_pixels, fs::read_file(noble_icon_file));
    noble_icon_file->close(noble_icon_file);

    fb->clear();
    fb->put_pix_image_center(fb->get_width() / 2, fb->get_height() / 2, noble_icon_pixels.data());

    AU_TRY_DISCARD(start_xt_loader());

    while (true)
    {
    }

    return {};
  }
} // namespace nos::loader

#include <platform.hpp>

extern "C"
{
  using namespace nos::loader;

  // MSVC-ABI targets ref this
  int _fltused = 0; // NOLINT(readability-identifier-naming)

  auto EFIAPI efi_main(efi::Handle image_handle, efi::SystemTable *system_table) -> efi::EStatus
  {
    efi::initialize(image_handle, system_table);
    platform::install();

    auto result = run();
    return result.is_ok() ? efi::EStatus::Success : result.unwrap_err();
  }
}