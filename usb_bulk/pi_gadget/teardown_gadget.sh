#!/usr/bin/env bash

GADGET_DIR="/sys/kernel/config/usb_gadget/ubst_gadget"
FFS_DIR="/dev/ffs/usb-bulk"

if [ "$EUID" -ne 0 ]; then
  echo "Error: Must be run as root (sudo)."
  exit 1
fi

if [ -d "$GADGET_DIR" ]; then
  if [ -f "$GADGET_DIR/UDC" ]; then
    echo "" > "$GADGET_DIR/UDC" 2>/dev/null || true
  fi

  umount "$FFS_DIR" 2>/dev/null || true
  rm -f "$GADGET_DIR/os_desc/c.1" 2>/dev/null || true
  rm -f "$GADGET_DIR/configs/c.1/ffs.usb_bulk" 2>/dev/null || true
  rmdir "$GADGET_DIR/configs/c.1/strings/0x409" 2>/dev/null || true
  rmdir "$GADGET_DIR/configs/c.1" 2>/dev/null || true
  rmdir "$GADGET_DIR/functions/ffs.usb_bulk" 2>/dev/null || true
  rmdir "$GADGET_DIR/strings/0x409" 2>/dev/null || true
  rmdir "$GADGET_DIR" 2>/dev/null || true
fi

if [ -d "/sys/kernel/config/usb_gadget/pi_composite" ]; then
  echo "3f980000.usb" > /sys/kernel/config/usb_gadget/pi_composite/UDC 2>/dev/null || true
fi

echo "Gadget teardown complete."
