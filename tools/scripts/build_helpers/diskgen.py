#!/usr/bin/python3

# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

import datetime
from copy import copy
from pathlib import Path
from pyfatfs.PyFat import PyFat
from pyfatfs.EightDotThree import EightDotThree
from pyfatfs.FATDirectoryEntry import FATDirectoryEntry, make_lfn_entry
from pyfatfs._exceptions import PyFATException
from gpt_image.disk import Disk
from gpt_image.partition import Partition, PartitionType
from build_helpers.util import report_status, report_error

OUT_DISK_SECTOR_SIZE = 512
LOADER_RES_DIR = Path(__file__).resolve().parents[3] / "loader" / "res"

class FatWriter:
  def __init__(self, fat: PyFat):
    self.fat = fat
    self.tz = datetime.datetime.now(datetime.timezone.utc).astimezone().tzinfo

  def _find(self, path: str):
    try:
      return self.fat.root_dir.get_entry(path)
    except PyFATException:
      return None

  def _new_entry(self, parent, name: str, attr: int = 0):
    short_name = EightDotThree(encoding=self.fat.encoding)
    short_name.set_str_name(short_name.make_8dot3_name(name, parent))
    entry = FATDirectoryEntry.new(name=short_name, tz=self.tz, attr=attr, encoding=self.fat.encoding)
    if short_name.get_unpadded_filename() != name:
      entry.set_lfn_entry(make_lfn_entry(name, short_name))
    return entry

  def makedirs(self, path: str):
    parent = self.fat.root_dir
    for segment in filter(None, path.split("/")):
      existing = self._child(parent, segment)
      if existing is not None:
        if not existing.is_directory():
          raise PyFATException(f"'{segment}' exists and is not a directory")
        parent = existing
        continue

      newdir = self._new_entry(parent, segment, FATDirectoryEntry.ATTR_DIRECTORY)
      first_cluster = self.fat.allocate_bytes(FATDirectoryEntry.FAT_DIRECTORY_HEADER_SIZE * 2, erase=True)[0]
      newdir.set_cluster(first_cluster)

      dot_sn = EightDotThree()
      dot_sn.set_byte_name(b".          ")
      dot = copy(newdir)
      dot.name = dot_sn
      dot.lfn_entry = None
      dot._parent = None

      dotdot_sn = EightDotThree()
      dotdot_sn.set_byte_name(b"..         ")
      dotdot = copy(parent)
      dotdot.name = dotdot_sn
      dotdot.lfn_entry = None
      dotdot._parent = None
      if parent is self.fat.root_dir:
        dotdot.set_cluster(0)

      newdir.add_subdirectory(dot)
      newdir.add_subdirectory(dotdot)
      self.fat.update_directory_entry(newdir)

      parent.add_subdirectory(newdir)
      self.fat.update_directory_entry(parent)
      self.fat.flush_fat()
      parent = newdir

  def write_file(self, path: str, data: bytes):
    dir_path, _, name = path.rstrip("/").rpartition("/")
    parent = self._find(dir_path) if dir_path else self.fat.root_dir
    if parent is None or not parent.is_directory():
      raise PyFATException(f"Parent directory of '{path}' does not exist")
    if self._child(parent, name) is not None:
      raise PyFATException(f"'{path}' already exists")

    entry = self._new_entry(parent, name)
    if data:
      first_cluster = self.fat.allocate_bytes(len(data))[0]
      entry.set_cluster(first_cluster)
      self.fat.write_data_to_cluster(data, first_cluster)
      entry.filesize = len(data)

    parent.add_subdirectory(entry)
    self.fat.update_directory_entry(parent)
    self.fat.flush_fat()

  @staticmethod
  def _child(parent, name: str):
    try:
      return parent._search_entry(name)
    except PyFATException:
      return None

def format_partition(dist_dir: Path, disk, part, label, fs_callback):
  TMP_PART_IMG_PATH = dist_dir / "tmp_part.img"

  part_offset = part.first_lba * OUT_DISK_SECTOR_SIZE
  part_size = (part.last_lba - part.first_lba + 1) * OUT_DISK_SECTOR_SIZE

  with open(TMP_PART_IMG_PATH, "wb") as f:
    f.truncate(part_size)

  fat = PyFat()
  fat.mkfs(
    str(TMP_PART_IMG_PATH.resolve()),
    fat_type=PyFat.FAT_TYPE_FAT32,
    size=part_size,
    sector_size=OUT_DISK_SECTOR_SIZE,
    label=label
  )
  fat.close()

  fat = PyFat()
  fat.open(str(TMP_PART_IMG_PATH.resolve()))
  try:
    fs_callback(FatWriter(fat))
  finally:
    fat.close()

  with open(disk.image_path, "r+b") as disk_f, open(TMP_PART_IMG_PATH, "rb") as part_f:
    disk_f.seek(part_offset)
    disk_f.write(part_f.read())

  TMP_PART_IMG_PATH.unlink(missing_ok=True)

def build_disk_image(dist_dir: Path, out_disk_path: Path, boot_efi_name: str):
  report_status("Building Disk Image..")
  out_disk_path.unlink(missing_ok=True)
  try:
    disk = Disk(str(out_disk_path.resolve()), OUT_DISK_SECTOR_SIZE)
    disk.create(128 * 1024 * 1024)
    efi_part = Partition("EFI", 64 * 1024 * 1024, PartitionType.EFI_SYSTEM_PARTITION.value)
    os_part = Partition("OS", 36 * 1024 * 1024, PartitionType.BASIC_DATA_PARTITION.value)
    disk.table.partitions.add(efi_part)
    disk.table.partitions.add(os_part)
    disk.commit()

    def setup_efi_part(f):
      f.makedirs("/EFI/BOOT")
      f.write_file(f"/EFI/BOOT/{boot_efi_name}", (dist_dir / "bin" / boot_efi_name).read_bytes())

      f.makedirs("/EFI/NOBLE")
      f.write_file(f"/EFI/NOBLE/LOADER.EFI", (dist_dir / "bin" / "LOADER.EFI").read_bytes())
      for res in sorted(LOADER_RES_DIR.rglob("*")):
        dest = f"/EFI/NOBLE/{res.relative_to(LOADER_RES_DIR).as_posix()}"
        if res.is_dir():
          f.makedirs(dest)
        else:
          f.write_file(dest, res.read_bytes())

    def setup_os_part(f):
      f.write_file("/kernel", (dist_dir / "bin" / "kernel").read_bytes())

    format_partition(dist_dir, disk, efi_part, "EFI_BOOT", setup_efi_part)
    format_partition(dist_dir, disk, os_part, "OS", setup_os_part)

  except Exception as e:
    report_error(f"Disk Image Build Failed ({e}). Aborting..")
    exit(-1)
