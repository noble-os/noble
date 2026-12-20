#!/usr/bin/python3

# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

import subprocess
import sys
import venv
import shutil
from pathlib import Path
from build_helpers.util import run_cmd_step, report_status, report_error

def submodule_paths(root_dir: Path) -> list[str]:
  if not (root_dir / ".gitmodules").is_file():
    return []
  result = subprocess.run(
    ["git", "config", "--file", ".gitmodules", "--get-regexp", r"^submodule\..*\.path$"],
    cwd=root_dir, check=False, capture_output=True, text=True,
  )
  if result.returncode not in (0, 1):
    sys.exit(f"error: failed to read .gitmodules: {result.stderr.strip()}")
  return [line.split(maxsplit=1)[1] for line in result.stdout.splitlines() if line.strip()]

def ensure_submodules(root_dir: Path):
  missing = []
  for path in submodule_paths(root_dir):
    sub_dir = root_dir / path
    if not (sub_dir / ".git").exists():
      missing.append(path)

  if not missing:
    return

  run_cmd_step("Submodule Sync", ["git", "submodule", "sync", "--recursive", "--", *missing])
  run_cmd_step("Submodule Update", ["git", "submodule", "update", "--init", "--recursive", "--", *missing])

def setup_venv(root_dir: Path, build_env_dir: Path) -> Path:
  package_list_path = root_dir / "tools" / "scripts" / "build_helpers" / "packages.txt"
  if not package_list_path.exists():
    report_error("Build helper's packages.txt is missing. Source tree could be corrupted, please reclone. Aborting..")
    exit(-1)
  package_list = []
  with open(package_list_path, "r") as f:
    package_list = [line.strip() for line in f if line.strip() and not line.lstrip().startswith("#")]

  venv_dir = build_env_dir / "venv"
  venv_python = (venv_dir / "Scripts" / "python.exe") if (sys.platform == "win32") else (venv_dir / "bin" / "python")

  if not venv_python.exists():
    venv.create(venv_dir, with_pip=True)
    run_cmd_step(f"Package Install", [str(venv_python), "-m", "pip", "install", "--quiet", *package_list])

  with open(build_env_dir / "python_path.cache", "w") as f:
    f.write(str(venv_python))
    f.write('\n')

  return venv_python

def setup_noble_build(root_dir: Path, build_env_dir: Path) -> Path:
  if build_env_dir.exists() and (build_env_dir / "python_path.cache").exists():
    with open(build_env_dir / "python_path.cache", "r") as f:
      venv_python = Path(f.read().split('\n')[0])
      if venv_python.exists():
        return venv_python
    shutil.rmtree(build_env_dir)

  report_status("Setting up for the First Build..")
  ensure_submodules(root_dir)
  build_env_dir.mkdir(exist_ok=True)
  return setup_venv(root_dir, build_env_dir)
