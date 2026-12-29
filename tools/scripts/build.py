#!/usr/bin/python3

# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

from build_helpers.setup import setup_noble_build
from build_helpers.util import report_status, report_error, run_cmd_step
from build_helpers.validate import require_auxid, validate_strict

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parents[2]
BUILD_ENV_DIR = ROOT_DIR / ".buildenv"
SUPPORTED_ARCHS = ("amd64", "arm64")

def parse_args(args: list[str]) -> argparse.Namespace:
  parser = argparse.ArgumentParser(description="Configure and build NobleOS.")
  parser.add_argument(
    "--arch",
    choices=SUPPORTED_ARCHS,
    default="amd64",
    help="target architecture (default: amd64)",
  )
  parser.add_argument(
    "--skip-validation",
    action="store_true"
  )
  return parser.parse_args(args)

def main(args: list[str]):
  opts = parse_args(args[1:])

  if shutil.which("cmake") is None:
    report_error("Failed to find cmake")
    exit(-1)
  require_auxid()

  if Path(sys.prefix).resolve() != (BUILD_ENV_DIR / "venv").resolve():
    venv_python = setup_noble_build(ROOT_DIR, BUILD_ENV_DIR)
    result = subprocess.run(
        [str(venv_python), str(Path(__file__).resolve()), *sys.argv[1:]]
    )
    sys.exit(result.returncode)

if __name__ == "__main__":
  try:
    main(sys.argv)
  except subprocess.CalledProcessError as e:
    sys.exit(e.returncode)

from build_helpers.diskgen import build_disk_image

def buildenv_main(args: list[str]):
  opts = parse_args(args[1:])
  selected_arch = opts.arch

  if not opts.skip_validation:
    validate_strict(ROOT_DIR, selected_arch)

  build_dir = ROOT_DIR / "out" / selected_arch
  
  if not (build_dir / "CMakeCache.txt").is_file():
    run_cmd_step("Configure", ["cmake", "-S", str(ROOT_DIR), "-B", str(build_dir), f"-DNOBLEOS_ARCH={selected_arch}"] + (["-G", "Ninja"] if shutil.which("ninja") else []))
  
  run_cmd_step("Build", ["cmake", "--build", str(build_dir)])

  dist_dir = build_dir / "dist"
  build_disk_image(dist_dir, dist_dir / "nobleos.img", "BOOTX64.EFI" if selected_arch == "amd64" else "BOOTAA64.EFI")

buildenv_main(sys.argv)
