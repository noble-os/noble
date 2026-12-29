#!/usr/bin/python3

# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

import re
import subprocess

_ANSI_RE = re.compile(r"\x1b\[[0-9;]*[A-Za-z]")
# file:line:col: warning: ...   (clang/gcc)
_DIAG_RE = re.compile(r"^(?P<loc>.+?):\d+(?::\d+)?: (?P<kind>warning|error|note|remark): ")
# lld-link: warning: ...   /   clang: warning: ...   /   CMake Warning at ...
_TOOL_WARN_RE = re.compile(r"^(?:[\w.+-]+: warning: |CMake (?:Deprecation )?Warning)")
_INCLUDED_FROM_RE = re.compile(r"^In file included from ")
# Lines that end a diagnostic block
_BOUNDARY_RE = re.compile(r"^(?:\[\d+/\d+\]|FAILED:|ninja: |\d+ warnings? (?:and \d+ errors? )?generated\.|-- )")

def _extract_warnings(text):
  """Return deduplicated warning blocks (lists of lines) found in compiler/linker output."""
  blocks, seen = [], set()
  current, pending_includes = None, []

  def flush():
    nonlocal current
    if current:
      # Key on the warning line itself: a header warning repeats once per TU that includes it
      key = next(l for l in current if not _INCLUDED_FROM_RE.match(l))
      if key not in seen:
        seen.add(key)
        blocks.append(current)
    current = None

  for raw in text.splitlines():
    line = _ANSI_RE.sub("", raw).rstrip()
    m = _DIAG_RE.match(line)
    if _INCLUDED_FROM_RE.match(line):
      flush()
      pending_includes.append(line)
    elif m and m.group("kind") == "warning" or (not m and _TOOL_WARN_RE.match(line)):
      flush()
      current = pending_includes + [line]
      pending_includes = []
    elif m and m.group("kind") in ("note", "remark") and current is not None:
      current.append(line)
    elif m or _BOUNDARY_RE.match(line):
      flush()
      pending_includes = []
    elif current is not None:
      if line == "" and current[0].startswith("CMake"):
        current.append(line)  # CMake warnings contain blank lines; ended by "-- " or next block
      elif line == "":
        flush()
      else:
        current.append(line)
    elif not line.startswith(" "):
      pending_includes = []  # gcc-style "                 from x.h:3," lines keep the chain
    elif pending_includes:
      pending_includes.append(line)
  flush()

  # Trim trailing blank lines (from CMake blocks)
  for b in blocks:
    while b and b[-1] == "":
      b.pop()
  return blocks

def _colorize_diag_line(line):
  m = _DIAG_RE.match(line) or _TOOL_WARN_RE.match(line)
  if m:
    line = re.sub(r"\b(warning)(:)", "\033[1;35m\\1\033[0m\\2", line, count=1)
    line = re.sub(r"\b(note)(:)", "\033[1;36m\\1\033[0m\\2", line, count=1)
    line = re.sub(r"(\[-W[\w=+-]+\])$", "\033[2m\\1\033[0m", line)
    return f"\033[1m{line}\033[0m" if line.startswith(("CMake",)) else line
  gutter = line.split("|", 1)[1] if re.match(r"^\s*\|", line) else line
  if "^" in gutter and set(gutter.strip()) <= set("^~ "):
    return f"\033[32m{line}\033[0m"
  if _INCLUDED_FROM_RE.match(line):
    return f"\033[2m{line}\033[0m"
  return line

def report_warnings(name, blocks):
  if not blocks:
    return
  report_warn(f"{name} Step produced {len(blocks)} warning{'s' if len(blocks) != 1 else ''}:")
  for block in blocks:
    print()
    for line in block:
      print("  " + _colorize_diag_line(line))
  print(flush=True)

def report_status(s):
  print(f"\033[34m[NOBLE]: {s}\033[39m", flush=True)

def report_success(s):
  print(f"\033[32m[NOBLE]: {s}\033[39m", flush=True)

def report_warn(s):
  print(f"\033[33m[NOBLE]: {s}\033[39m", flush=True)

def report_error(s):
  print(f"\033[31m[NOBLE]: {s}\033[39m", flush=True)

def run_cmd_step(name, cmd, **options):
  report_status(f"Running {name} Step..")
  result = subprocess.run(cmd, capture_output=True, check=False, **options)
  stdout = result.stdout.decode(errors="replace")
  stderr = result.stderr.decode(errors="replace")
  if result.returncode != 0:
    print(stdout)
    if stderr.strip():
      print(stderr)
    report_error(f"{name} Step Failed. Aborting..")
    exit(result.returncode)
  report_warnings(name, _extract_warnings(stdout + "\n" + stderr))
