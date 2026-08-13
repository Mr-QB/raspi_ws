#!/usr/bin/env bash
# Install the bundled OV5640 module only when its vermagic matches this kernel.
set -euo pipefail
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
RELEASE=$(uname -r)
SOURCE="$ROOT/kernel_modules/$RELEASE/ov5640.ko"
TARGET="/lib/modules/$RELEASE/kernel/drivers/media/i2c/ov5640.ko"

if [ ! -f "$SOURCE" ]; then
  echo "[FAIL] No bundled OV5640 module for kernel $RELEASE"
  echo "Install the matching raspberrypi-kernel package or build the module for this kernel."
  exit 1
fi
if ! modinfo -F vermagic "$SOURCE" | grep -q "^$RELEASE"; then
  echo "[FAIL] Bundled module vermagic does not match $RELEASE"
  exit 1
fi
sudo install -D -m 0644 "$SOURCE" "$TARGET"
sudo depmod -a "$RELEASE"
echo ov5640 | sudo tee /etc/modules-load.d/pcam5c.conf >/dev/null
sudo modprobe ov5640
echo "[PASS] Installed and loaded $TARGET"
