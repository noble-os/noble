#!/usr/bin/python3

import os
import fs
from pathlib import Path
from pyfatfs.PyFat import PyFat
from gpt_image.disk import Disk
from gpt_image.partition import Partition, PartitionType
from build_helpers.util import report_status, report_error

OUT_DISK_SECTOR_SIZE = 512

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

  with fs.open_fs(f"fat://{os.path.abspath(TMP_PART_IMG_PATH)}") as fat_fs:
    fs_callback(fat_fs)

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
      f.makedirs("/EFI/BOOT", recreate=True)
      with open(dist_dir/ "bin" / boot_efi_name, "rb") as fo:
        f.writefile(f"/EFI/BOOT/{boot_efi_name}", fo)

    def setup_os_part(f):
      with open(dist_dir / "bin" / "kernel", "rb") as fo:
        f.writefile("/kernel", fo)

    format_partition(dist_dir, disk, efi_part, "EFI_BOOT", setup_efi_part)
    format_partition(dist_dir, disk, os_part, "OS", setup_os_part)

  except Exception as e:
    report_error(f"Disk Image Build Failed ({e}). Aborting..")
    exit(-1)
