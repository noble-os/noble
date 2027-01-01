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
#include <base/base.hpp>
#include <base/pe.hpp>
#include <base/xtloader.hpp>
#include <auxid/bytes.hpp>
#include <auxid/macros.hpp>
#include <base/print.hpp>
#include <base/framebuffer.hpp>
#include <efi/device.hpp>
#include <efi/memory_map.hpp>
#include <cpu-check.hpp>
#include <memory-regions.hpp>
#include <platform.hpp>

#include <array>
#include <memory>
#include <span>

namespace nos::loader
{
  // Null if the device has no screen whose pixels are in memory.
  auto open_linear_fb(const efi::Device &device) -> std::unique_ptr<nos::base::IFramebuffer AU_IN(static)>
  {
    const auto found = device.find<efi::GraphicsOutputProtocol>();
    if (found.is_err())
      return nullptr;

    // SAFETY: find() gives no null, and the firmware keeps what its interface leads to. With these two formats, all
    // rows of the screen are mapped at frame_buffer_base, with 32 bits for each pixel, and nothing else of the loader
    // draws.
    AU_UNSAFE
    {
      const efi::GraphicsOutputProtocol *const gop = found.unwrap();
      if (!gop->mode || !gop->mode->info || gop->mode->frame_buffer_base == 0)
        return nullptr;

      const auto &info = *gop->mode->info;
      const auto width = info.horizontal_resolution;
      const auto height = info.vertical_resolution;
      const auto stride = info.pixels_per_scan_line;
      const std::span<u32> memory(reinterpret_cast<u32 *>(gop->mode->frame_buffer_base), usize{stride} * height);

      if (info.pixel_format == efi::EGraphicsPixelFormat::PixelRedGreenBlueReserved8BitPerColor)
        return nos::base::IFramebuffer::create_rgbx(memory, width, height, stride);
      if (info.pixel_format == efi::EGraphicsPixelFormat::PixelBlueGreenRedReserved8BitPerColor)
        return nos::base::IFramebuffer::create_bgrx(memory, width, height, stride);
      return nullptr;
    }
  }

  auto console_device() -> efi::Device
  {
    // SAFETY: the system table is there from the start, and the handle in it is the firmware's.
    AU_UNSAFE return efi::Device(efi::g_st->console_out_handle);
  }

  // The screen of the console, or else the first one that works. Null if there is none.
  auto get_framebuffer() -> std::unique_ptr<nos::base::IFramebuffer AU_IN(static)>
  {
    if (auto fb = open_linear_fb(console_device()); fb != nullptr)
      return fb;

    const auto devices = efi::find_devices<efi::GraphicsOutputProtocol>();
    if (devices.is_err())
      return nullptr;
    for (const efi::Device &device : devices.unwrap())
    {
      if (device.find<efi::DevicePathProtocol>().is_err())
        continue;
      if (auto fb = open_linear_fb(device); fb != nullptr)
        return fb;
    }
    return nullptr;
  }

#if LOADER_ARCH_ARM64
  constexpr u16 PE_MACHINE = base::pe::MACHINE_ARM64;
#else
  constexpr u16 PE_MACHINE = base::pe::MACHINE_AMD64;
#endif

  // The headers of a PE file whose headers and sections are known to lie inside both the file and the image.
  struct PeHeaders
  {
    base::pe::NtHeaders64 nt{};
    Vec<base::pe::SectionHeader> sections;
  };

  auto section_copy_size(const base::pe::SectionHeader &section) -> u32
  {
    return (section.raw_size > section.virtual_size) ? section.virtual_size : section.raw_size;
  }

  auto parse_pe(std::span<const u8> pe) -> efi::EfiResult<PeHeaders>
  {
    const auto dos = base::pe::try_load<base::pe::DosHeader>(pe, 0);
    if (!dos || dos->magic != base::pe::DOS_MAGIC)
      return fail(efi::EStatus::CompromisedData);

    const auto nt = base::pe::try_load<base::pe::NtHeaders64>(pe, dos->nt_offset);
    if (!nt || nt->signature != base::pe::NT_SIGNATURE)
      return fail(efi::EStatus::CompromisedData);
    if (nt->file.machine != PE_MACHINE || nt->optional.magic != base::pe::OPTIONAL_MAGIC_PE32_PLUS ||
        nt->optional.section_alignment > efi::PAGE_SIZE)
      return fail(efi::EStatus::Unsupported);

    const auto &optional = nt->optional;
    if (nt->file.optional_header_size < sizeof(base::pe::OptionalHeader64) || optional.headers_size > pe.size() ||
        optional.headers_size > optional.image_size || optional.entry_point == 0 ||
        optional.entry_point >= optional.image_size)
      return fail(efi::EStatus::CompromisedData);

    PeHeaders headers{*nt, {}};
    u64 offset = u64{dos->nt_offset} + base::pe::OPTIONAL_HEADER_OFFSET + nt->file.optional_header_size;
    for (u16 i = 0; i < nt->file.section_count; i++)
    {
      const auto s = base::pe::try_load<base::pe::SectionHeader>(pe, offset);
      if (!s)
        return fail(efi::EStatus::CompromisedData);
      const auto copy_size = section_copy_size(*s);
      if (u64{s->virtual_address} + s->virtual_size > optional.image_size ||
          (copy_size != 0 && u64{s->raw_offset} + copy_size > pe.size()))
        return fail(efi::EStatus::CompromisedData);
      headers.sections.push_back(*s);
      offset += sizeof(base::pe::SectionHeader);
    }

    return headers;
  }

  // `image` is the loaded image, which is going to run at `base_addr`.
  auto relocate_pe(std::span<u8> image, u64 base_addr, const base::pe::NtHeaders64 &nt) -> efi::EStatus
  {
    const u64 delta = base_addr - nt.optional.image_base; // may wrap around
    if (delta == 0)
      return efi::EStatus::Success;
    if ((nt.file.characteristics & base::pe::FILE_RELOCATIONS_STRIPPED) != 0)
      return efi::EStatus::Unsupported;
    if (nt.optional.directory_count <= base::pe::DIRECTORY_BASE_RELOCATION)
      return efi::EStatus::Success;

    const auto dir = nt.optional.directories[base::pe::DIRECTORY_BASE_RELOCATION];
    if (u64{dir.virtual_address} + dir.size > image.size())
      return efi::EStatus::CompromisedData;

    for (u64 offset = 0; offset < dir.size;)
    {
      const u64 block_at = dir.virtual_address + offset;
      const auto block = base::pe::try_load<base::pe::RelocationBlock>(image, block_at);
      if (!block || block->block_size < sizeof(base::pe::RelocationBlock) || block->block_size > dir.size - offset)
        return efi::EStatus::CompromisedData;

      const auto count = (block->block_size - sizeof(base::pe::RelocationBlock)) / sizeof(u16);
      for (u64 i = 0; i < count; i++)
      {
        const auto entry =
            bytes::try_load_le<u16>(image, block_at + sizeof(base::pe::RelocationBlock) + i * sizeof(u16));
        if (!entry)
          return efi::EStatus::CompromisedData;
        const u32 type = *entry >> 12;
        if (type == base::pe::RELOCATION_ABSOLUTE)
          continue;
        if (type != base::pe::RELOCATION_DIR64)
          return efi::EStatus::Unsupported;

        const u64 target = u64{block->page_rva} + (*entry & 0xfff);
        const auto value = bytes::try_load_le<u64>(image, target);
        if (!value || !bytes::try_store_le<u64>(image, target, *value + delta))
          return efi::EStatus::CompromisedData;
      }

      offset += block->block_size;
    }

    return efi::EStatus::Success;
  }

  // Memory of the firmware for code, which starts out as zeros. Frees it, unless leave() was called.
  class AU_TRUSTED("owns the pages until leave(), so nothing else frees or uses them") CodePages final
  {
public:
    [[nodiscard]] static auto allocate(efi::Size size) -> efi::EfiResult<CodePages>
    {
      const auto page_count = efi::size_to_pages(size);
      efi::PhysicalAddress address{};
      // SAFETY: the firmware gives whole pages that nothing else uses, at least `size` bytes, and maps them where they
      // are.
      AU_UNSAFE
      {
        AU_TRY_DISCARD(efi::check(efi::g_bs->allocate_pages(efi::EAllocateType::AllocateAnyPages,
                                                            efi::EMemoryType::LoaderCode, page_count, &address)));
        memset(reinterpret_cast<void *>(address), 0, size);
        return CodePages(std::span<u8>(reinterpret_cast<u8 *>(address), size), page_count);
      }
    }

    CodePages(CodePages &&other) noexcept : m_bytes(other.m_bytes), m_page_count(other.m_page_count)
    {
      other.m_bytes = {};
      other.m_page_count = 0;
    }

    CodePages(const CodePages &) = delete;
    auto operator=(const CodePages &) -> CodePages & = delete;
    auto operator=(CodePages &&) -> CodePages & = delete;

    ~CodePages()
    {
      // SAFETY: this is the only owner, and the count is the one that it was allocated with.
      AU_UNSAFE if (m_page_count != 0) efi::g_bs->free_pages(address(), m_page_count);
    }

    [[nodiscard]] auto bytes() -> std::span<u8>
    {
      return m_bytes;
    }

    [[nodiscard]] auto address() const -> u64
    {
      // SAFETY: only the number is used.
      AU_UNSAFE return reinterpret_cast<u64>(m_bytes.data());
    }

    // The memory stays from now on, for the code in it.
    auto leave() -> void
    {
      m_page_count = 0;
    }

private:
    CodePages(std::span<u8> bytes, efi::Size page_count) : m_bytes(bytes), m_page_count(page_count)
    {
    }

    std::span<u8> m_bytes;
    efi::Size m_page_count = 0;
  };

  // Makes code that was written through the data cache visible to instruction fetches.
  auto sync_instruction_cache([[maybe_unused]] std::span<const u8> code) -> void
  {
#if LOADER_ARCH_ARM64
    // SAFETY: these instructions only read a register and write back caches, at addresses inside of `code`, rounded
    // down to a cache line.
    AU_UNSAFE
    {
      const auto start = reinterpret_cast<u64>(code.data());
      u64 ctr;
      __asm__ volatile("mrs %0, ctr_el0" : "=r"(ctr));
      const u64 dcache_line = u64{4} << ((ctr >> 16) & 0xf);
      const u64 icache_line = u64{4} << (ctr & 0xf);
      const u64 end = start + code.size();

      for (u64 addr = start & ~(dcache_line - 1); addr < end; addr += dcache_line)
        __asm__ volatile("dc cvau, %0" : : "r"(addr) : "memory");
      __asm__ volatile("dsb ish" : : : "memory");
      for (u64 addr = start & ~(icache_line - 1); addr < end; addr += icache_line)
        __asm__ volatile("ic ivau, %0" : : "r"(addr) : "memory");
      __asm__ volatile("dsb ish\n\tisb" : : : "memory");
    }
#endif
  }

  // Copies `from` to `at`. False if there is no room.
  [[nodiscard]] auto copy_into(std::span<u8> image, u64 at, std::span<const u8> from) -> bool
  {
    if (at > image.size())
      return false;
    return bytes::Writer(image.subspan(at)).write_bytes(from);
  }

  struct LoadedImage
  {
    u64 base{};
    u64 size{};
    u64 entry_point{}; // An address.
  };

  // The image stays in memory.
  auto load_pe(std::span<const u8> pe) -> efi::EfiResult<LoadedImage>
  {
    AU_TRY_VAR(headers, parse_pe(pe));
    const auto &nt = headers.nt;

    AU_TRY_VAR(pages, CodePages::allocate(nt.optional.image_size));
    if (!copy_into(pages.bytes(), 0, pe.first(nt.optional.headers_size)))
      return fail(efi::EStatus::CompromisedData);

    // Discardable sections are copied too: .reloc is one of them.
    for (const auto &s : headers.sections)
    {
      const auto copy_size = section_copy_size(s);
      if (copy_size != 0 && !copy_into(pages.bytes(), s.virtual_address, pe.subspan(s.raw_offset, copy_size)))
        return fail(efi::EStatus::CompromisedData);
    }

    const u64 address = pages.address();
    AU_TRY_DISCARD(efi::check(relocate_pe(pages.bytes(), address, nt)));

    sync_instruction_cache(pages.bytes());

    pages.leave();
    return LoadedImage{
        .base = address, .size = nt.optional.image_size, .entry_point = address + nt.optional.entry_point};
  }

  auto clear_console() -> void
  {
    // SAFETY: the system table and its console are there until the boot services end.
    AU_UNSAFE efi::g_st->con_out->clear_screen(efi::g_st->con_out);
  }

  auto print_memory_map(const efi::MemoryMap &map) -> void
  {
    for (efi::Size i = 0; i < map.count(); ++i)
    {
      const auto descriptor = map.at(i);
      if (!descriptor)
        break;
      base::println("Memory, Type: {}, Start: {:#x}, NumPages: {}, Attributes: {:#x}",
                    static_cast<u32>(descriptor->type), descriptor->physical_start, descriptor->number_of_pages,
                    descriptor->attribute);
    }
  }

  auto print_memory_regions(std::span<const MemoryRegion> regions) -> void
  {
    for (const MemoryRegion &region : regions)
      base::println("Region, Start: {:#x}, Size: {:#x}, Type: {}", region.base, region.size, to_string(region.type));
  }

  // For when there is no console any more, but the screen is still there.
  [[noreturn]] auto halt_with_red_screen(base::IFramebuffer &fb) -> void
  {
    fb.fill_pixels(0, 0, fb.get_width(), fb.get_height(), 0, 0, 200);
    base::halt();
  }

  // Ends the boot services, and jumps to the XT loader. Only returns if that fails before they end.
  auto start_xt_loader(const LoadedImage &image, base::IFramebuffer &fb) -> efi::EfiResult<>
  {
    // SAFETY: only the number is used.
    AU_UNSAFE const auto fb_address = reinterpret_cast<usize>(fb.get_memory());

    // The firmware does not say where these are, or only as a part of something else.
    const std::array<MemoryRegion, 2> extra_regions{{
        {.base = fb_address,
         .size = u64{fb.get_stride()} * fb.get_height() * sizeof(u32),
         .type = EMemoryRegionType::Framebuffer},
        {.base = image.base, .size = image.size, .type = EMemoryRegionType::XTLoader},
    }};

    AU_TRY_VAR(memory_map, efi::MemoryMap::read());
    Vec<MemoryRegion> regions;
    regions.resize(memory_region_capacity(memory_map, extra_regions.size()));

    // Only to show them. The ones for the XT loader come from the final map.
    print_memory_map(memory_map);
    const auto shown_count = build_memory_regions(memory_map, extra_regions, regions);
    if (shown_count == 0)
      return fail(efi::EStatus::BufferTooSmall);
    print_memory_regions(std::span<const MemoryRegion>(regions).first(shown_count));

    // SAFETY: all files are closed, and from here on, nothing allocates, frees, prints or returns to the firmware.
    AU_UNSAFE if (efi::exit_boot_services(memory_map).is_err()) halt_with_red_screen(fb);

    const auto region_count = build_memory_regions(memory_map, extra_regions, regions);
    if (region_count == 0)
      halt_with_red_screen(fb);

    // SAFETY: only the number is used.
    AU_UNSAFE const auto regions_address = reinterpret_cast<usize>(regions.data());

    base::xtloader::XTLoadInfo xt_load_info{
        .framebuffer =
            {
                .base = fb_address,
                .width = fb.get_width(),
                .height = fb.get_height(),
                .stride = fb.get_stride(),
                .is_bgr = fb.is_format_bgr(),
            },
        .memory_map =
            {
                .base = memory_map.address(),
                .size = memory_map.size(),
                .descriptor_size = memory_map.descriptor_size(),
                .descriptor_version = memory_map.descriptor_version(),
            },
        .memory_regions =
            {
                .base = regions_address,
                .count = region_count,
            },
    };

    // SAFETY: load_pe() gave the address of the entry point of the XT loader, which has this type.
    AU_UNSAFE reinterpret_cast<base::xtloader::EntryPoint>(image.entry_point)(xt_load_info);

    base::halt();
  }

  auto run() -> efi::EfiResult<>
  {
    clear_console();

    {
      const auto result = check_cpu();
      if (result.is_err())
        panic(result.err().c_str());
    }

    auto fb = get_framebuffer();
    if (fb == nullptr)
      panic("failed to find a suitable GOP.");

    Vec<u8> noble_icon_pixels;
    {
      AU_TRY_VAR(noble_icon_file, fs::find_file_on_image_volume(u"\\EFI\\NOBLE\\noble-logo-mark.pix"));
      noble_icon_pixels = AU_TRY(fs::read_file(noble_icon_file));
    }

    fb->clear();
    fb->put_pix_image_center(fb->get_width() / 2, fb->get_height() / 2, noble_icon_pixels);

    Vec<u8> xt_loader_data;
    {
      AU_TRY_VAR(xt_loader_file, fs::find_file_on_image_volume(u"\\EFI\\NOBLE\\xtloader"));
      xt_loader_data = AU_TRY(fs::read_file(xt_loader_file));
    }

    AU_TRY_VAR(xt_loader, load_pe(xt_loader_data));
    return start_xt_loader(xt_loader, *fb);
  }
} // namespace nos::loader

extern "C"
{
  using namespace nos::loader;

  // MSVC-ABI targets ref this
  int _fltused = 0; // NOLINT(readability-identifier-naming)

  AU_NEEDS_TRUSTED("only the firmware calls it")

  // SAFETY: the firmware calls it once, with the handle of this program and the system table.
  AU_UNSAFE auto EFIAPI efi_main(efi::Handle image_handle, efi::SystemTable *system_table) -> efi::EStatus
  {
    efi::initialize(image_handle, system_table);
    platform::install();

    auto result = run();
    return result.is_ok() ? efi::EStatus::Success : result.unwrap_err();
  }
}
