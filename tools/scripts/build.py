#!/usr/bin/python3

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

ROOT_DIR = Path(__file__).resolve().parents[2]
SUPPORTED_ARCHS = ("amd64", "arm64")

def run(cmd: list[str]):
  print("+ " + " ".join(cmd), flush=True)
  subprocess.run(cmd, cwd=ROOT_DIR, check=True)

def parse_args(args: list[str]) -> argparse.Namespace:
  parser = argparse.ArgumentParser(description="Configure and build NobleOS.")
  parser.add_argument(
    "--arch",
    choices=SUPPORTED_ARCHS,
    default="amd64",
    help="target architecture (default: amd64)",
  )
  return parser.parse_args(args)

def submodule_paths() -> list[str]:
  if not (ROOT_DIR / ".gitmodules").is_file():
    return []
  result = subprocess.run(
    ["git", "config", "--file", ".gitmodules", "--get-regexp", r"^submodule\..*\.path$"],
    cwd=ROOT_DIR, check=False, capture_output=True, text=True,
  )
  if result.returncode not in (0, 1):
    sys.exit(f"error: failed to read .gitmodules: {result.stderr.strip()}")
  return [line.split(maxsplit=1)[1] for line in result.stdout.splitlines() if line.strip()]

def ensure_submodules():
  missing = []
  for path in submodule_paths():
    sub_dir = ROOT_DIR / path
    if not (sub_dir / ".git").exists():
      missing.append(path)

  if not missing:
    return

  print(f"Fetching missing submodules: {', '.join(missing)}", flush=True)
  run(["git", "submodule", "sync", "--recursive", "--", *missing])
  run(["git", "submodule", "update", "--init", "--recursive", "--", *missing])

def configure(arch: str, build_dir: Path):
  cmd = ["cmake", "-S", str(ROOT_DIR), "-B", str(build_dir), f"-DNOBLEOS_ARCH={arch}"]
  if shutil.which("ninja"):
    cmd += ["-G", "Ninja"]
  run(cmd)

def build(build_dir: Path):
  run(["cmake", "--build", str(build_dir)])

def main(args: list[str]):
  opts = parse_args(args[1:])
  arch = opts.arch

  if shutil.which("cmake") is None:
    sys.exit("error: cmake not found in PATH")

  ensure_submodules()

  build_dir = ROOT_DIR / "out" / arch
  if not (build_dir / "CMakeCache.txt").is_file():
    configure(arch, build_dir)

  build(build_dir)

if __name__ == "__main__":
  try:
    main(sys.argv)
  except subprocess.CalledProcessError as e:
    sys.exit(e.returncode)
