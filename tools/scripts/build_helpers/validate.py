#!/usr/bin/python3

# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

import os
import shutil
from pathlib import Path
from build_helpers.util import report_error, run_cmd_step

INSTALL_COMMAND = "curl -fsSL https://raw.githubusercontent.com/auxid-org/auxid-cli/main/install.sh | sh"

def require_auxid() -> str:
  """The path of the auxid tool, from PATH or from where its installer puts it. Exits if there is none."""
  home = Path(os.environ.get("AUXID_HOME") or Path.home() / ".auxid")
  auxid = shutil.which("auxid") or shutil.which("auxid", path=str(home / "bin"))
  if auxid is None:
    report_error("Failed to find auxid, which validates the code before every build. Install it with:")
    report_error(f"  {INSTALL_COMMAND}")
    exit(1)
  return auxid

def validate_strict(root_dir: Path, arch: str):
  """Checks the code for this architecture as Strict. Exits if anything is wrong with it."""
  # auxid has one build directory, and only configures it again when its own arguments change
  validate_dir = root_dir / "out" / "auxid"
  cache = validate_dir / "CMakeCache.txt"
  if cache.is_file() and f"NOBLEOS_ARCH:STRING={arch}" not in cache.read_text(errors="replace").splitlines():
    shutil.rmtree(validate_dir)

  run_cmd_step(
    "Strict Validation",
    [require_auxid(), "validate", "--profile=strict", "--compliance=error"],
    cwd=root_dir, env={**os.environ, "NOBLEOS_ARCH": arch},
  )
