#!/usr/bin/env bash

# SPDX-License-Identifier: GPL-3.0-or-later
# NobleOS - Copyright (C) 2026 IASoft PVT LTD <contact@iasoft.dev>

# Boots out/<arch>/dist/nobleos.img in QEMU and waits for the XT loader to print MARKER on the serial port.
# Fails right away if it reports a crash instead.
#
# usage: boot_check.sh <amd64|arm64> [timeout-seconds]
#
# Firmware is looked up in the usual Debian/Ubuntu and Homebrew locations; override it with
# NOBLE_FW_CODE and NOBLE_FW_VARS (VARS may be empty for a firmware without a vars file).

set -euo pipefail

ARCH="${1:?usage: boot_check.sh <amd64|arm64> [timeout-seconds]}"
TIMEOUT="${2:-120}"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
IMAGE="$ROOT_DIR/out/$ARCH/dist/nobleos.img"
WORK_DIR="$ROOT_DIR/out/$ARCH/boot-check"
SERIAL_LOG="$WORK_DIR/serial.log"
MARKER=$'[XTLOADER]: bootstrap successful.\r\n'
CRASH_MARKERS=('[PANIC]: ' '[EXCEPTION]: ' '[XTLOADER]: could not')

first_existing() {
  for f in "$@"; do
    if [[ -f "$f" ]]; then
      echo "$f"
      return
    fi
  done
}

case "$ARCH" in
  amd64)
    QEMU=qemu-system-x86_64
    FW_CODE="${NOBLE_FW_CODE:-$(first_existing \
      /usr/share/OVMF/OVMF_CODE_4M.fd /usr/share/OVMF/OVMF_CODE.fd \
      /opt/homebrew/share/qemu/edk2-x86_64-code.fd /usr/local/share/qemu/edk2-x86_64-code.fd)}"
    FW_VARS="${NOBLE_FW_VARS-$(first_existing \
      /usr/share/OVMF/OVMF_VARS_4M.fd /usr/share/OVMF/OVMF_VARS.fd \
      /opt/homebrew/share/qemu/edk2-i386-vars.fd /usr/local/share/qemu/edk2-i386-vars.fd)}"
    MACHINE=(-machine q35 -cpu max -vga std)
    DISK=(-drive "if=ide,format=raw,file=$WORK_DIR/nobleos.img")
    ;;
  arm64)
    QEMU=qemu-system-aarch64
    FW_CODE="${NOBLE_FW_CODE:-$(first_existing \
      /usr/share/AAVMF/AAVMF_CODE.fd \
      /opt/homebrew/share/qemu/edk2-aarch64-code.fd /usr/local/share/qemu/edk2-aarch64-code.fd)}"
    FW_VARS="${NOBLE_FW_VARS-$(first_existing /usr/share/AAVMF/AAVMF_VARS.fd)}"
    # ramfb gives the firmware a linear GOP framebuffer, which the loader requires.
    MACHINE=(-machine virt -cpu max -device ramfb -device qemu-xhci -device usb-kbd)
    DISK=(-drive "if=none,id=hd0,format=raw,file=$WORK_DIR/nobleos.img" -device virtio-blk-pci,drive=hd0,romfile=)
    ;;
  *)
    echo "unknown arch: $ARCH" >&2
    exit 2
    ;;
esac

[[ -f "$IMAGE" ]] || { echo "missing $IMAGE (run tools/scripts/build.py --arch $ARCH)" >&2; exit 2; }
[[ -n "$FW_CODE" ]] || { echo "no UEFI firmware found for $ARCH; set NOBLE_FW_CODE" >&2; exit 2; }

rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR"
cp "$IMAGE" "$WORK_DIR/nobleos.img"
: > "$SERIAL_LOG"

# pflash units must be the same size, so pad the code and vars copies to 64 MiB on arm64.
cp "$FW_CODE" "$WORK_DIR/code.fd"
FLASH=(-drive "if=pflash,format=raw,unit=0,readonly=on,file=$WORK_DIR/code.fd")
if [[ -n "$FW_VARS" ]]; then
  cp "$FW_VARS" "$WORK_DIR/vars.fd"
else
  : > "$WORK_DIR/vars.fd"
fi
if [[ "$ARCH" == arm64 ]]; then
  truncate -s 64M "$WORK_DIR/code.fd" "$WORK_DIR/vars.fd"
fi
if [[ -n "$FW_VARS" || "$ARCH" == arm64 ]]; then
  FLASH+=(-drive "if=pflash,format=raw,unit=1,file=$WORK_DIR/vars.fd")
fi

echo "Booting $ARCH with $FW_CODE (timeout ${TIMEOUT}s)"
"$QEMU" "${MACHINE[@]}" -m 1G -smp 1 "${FLASH[@]}" "${DISK[@]}" \
  -nic none -display none -monitor none -no-reboot -serial "file:$SERIAL_LOG" &
QEMU_PID=$!
trap 'kill "$QEMU_PID" 2>/dev/null || true' EXIT

found=0
crashed=0
for ((i = 0; i < TIMEOUT; i++)); do
  # grep splits patterns on newlines, so match the exact bytes (CR LF included) in python.
  if python3 -c 'import sys; sys.exit(sys.argv[2].encode() not in open(sys.argv[1], "rb").read())' \
      "$SERIAL_LOG" "$MARKER"; then
    found=1
    break
  fi
  if grep -qaF "${CRASH_MARKERS[@]/#/-e}" "$SERIAL_LOG"; then
    crashed=1
    sleep 2 # Lets the rest of the report arrive.
    break
  fi
  if ! kill -0 "$QEMU_PID" 2>/dev/null; then
    echo "QEMU exited before the marker appeared" >&2
    break
  fi
  sleep 1
done

echo "----- serial output ($SERIAL_LOG) -----"
tr -d '\033' < "$SERIAL_LOG" | tail -c 8000 || true
echo
echo "---------------------------------------"

if [[ "$found" == 1 ]]; then
  echo "PASS: $ARCH bootstrapped the XT loader"
  exit 0
fi
if [[ "$crashed" == 1 ]]; then
  echo "FAIL: $ARCH crashed; see the serial output above" >&2
  exit 1
fi
echo "FAIL: $ARCH did not bootstrap the XT loader within ${TIMEOUT}s" >&2
exit 1
