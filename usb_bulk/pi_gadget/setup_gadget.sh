#!/usr/bin/env bash
set -e

GADGET_DIR="/sys/kernel/config/usb_gadget/pi_composite"
FFS_DIR="/dev/ffs/usb-bulk"

if [ "$EUID" -ne 0 ]; then
  echo "Error: Must be run as root (sudo)."
  exit 1
fi

modprobe libcomposite 2>/dev/null || true
modprobe usb_f_fs 2>/dev/null || true

# Soft unbind UDC
if [ -f "$GADGET_DIR/UDC" ]; then
  echo "" > "$GADGET_DIR/UDC" 2>/dev/null || true
  sleep 1
fi

# Ensure ffs.usb_bulk function directory exists
mkdir -p "$GADGET_DIR/functions/ffs.usb_bulk" 2>/dev/null || true

# Mount FunctionFS
mkdir -p "$FFS_DIR"
if ! mountpoint -q "$FFS_DIR"; then
  mount -t functionfs usb_bulk "$FFS_DIR"
fi

echo "FunctionFS setup successfully on pi_composite at $FFS_DIR."
