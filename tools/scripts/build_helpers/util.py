#!/usr/bin/python3

# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

import subprocess

def report_status(s):
  print(f"\033[34m[NOBLE]: {s}\033[39m", flush=True)

def report_success(s):
  print(f"\033[32m[NOBLE]: {s}\033[39m", flush=True)

def report_warn(s):
  print(f"\033[33m[NOBLE]: {s}\033[39m", flush=True)

def report_error(s):
  print(f"\033[31m[NOBLE]: {s}\033[39m", flush=True)

def run_cmd_step(name, cmd):
  report_status(f"Running {name} Step..")
  result = subprocess.run(cmd, capture_output=True, check=False)
  if result.returncode != 0:
    print(result.stdout.decode())
    report_error(f"{name} Step Failed. Aborting..")
    exit(result.returncode)
