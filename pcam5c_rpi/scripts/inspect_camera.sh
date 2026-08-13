#!/usr/bin/env bash
set -u
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
mkdir -p "$ROOT/logs"
exec > >(tee "$ROOT/logs/inspect_camera_$(date +%Y%m%d_%H%M%S).log") 2>&1
echo "== I2C =="; i2cdetect -l
for bus in /dev/i2c-*; do [ -e "$bus" ] && { echo "== $bus =="; i2cdetect -y "${bus##*-}"; }; done
echo "== Media =="; v4l2-ctl --list-devices
CAMERA_MEDIA=""
for media in /dev/media*; do
    [ -e "$media" ] || continue
    if media-ctl -d "$media" -p 2>/dev/null | grep -q "ov5640"; then
        CAMERA_MEDIA="$media"
        break
    fi
done
if [ -n "$CAMERA_MEDIA" ]; then
    echo "OV5640 media device: $CAMERA_MEDIA"
    media-ctl -d "$CAMERA_MEDIA" -p
else
    echo "OV5640 media topology not found."
fi
echo "== rpicam =="; rpicam-hello --list-cameras
