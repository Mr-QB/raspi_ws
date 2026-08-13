#!/usr/bin/env bash
set -euo pipefail
export PATH=/usr/sbin:/usr/bin:/sbin:/bin
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CAPTURES="$ROOT/captures"
VIDEO=${VIDEO_DEVICE:-/dev/video0}
MEDIA=${MEDIA_DEVICE:-/dev/media3}
SENSOR='ov5640 10-003c'
WIDTH=${WIDTH:-640}
HEIGHT=${HEIGHT:-480}
PIXEL_FORMAT=UYVY

mkdir -p "$CAPTURES" "$ROOT/logs"
if ! media-ctl -d "$MEDIA" -p | grep -q "ov5640"; then
  echo "[FAIL] OV5640 media pipeline not detected on $MEDIA"; echo "CAMERA TEST: FAIL"; exit 1
fi
echo "[PASS] OV5640 detected on I2C and media pipeline"
if ! v4l2-ctl -d "$VIDEO" --all | grep -q "Driver name.*unicam"; then
  echo "[FAIL] expected Unicam capture device not found: $VIDEO"; echo "CAMERA TEST: FAIL"; exit 1
fi
echo "[PASS] Unicam capture device: $VIDEO"

media-ctl -d "$MEDIA" --set-v4l2 "\"$SENSOR\":0[fmt:UYVY8_1X16/${WIDTH}x${HEIGHT} field:none]"
v4l2-ctl -d "$VIDEO" --set-fmt-video="width=$WIDTH,height=$HEIGHT,pixelformat=$PIXEL_FORMAT"
for n in 001 002 003; do
  raw="$CAPTURES/test_$n.raw"; image="$CAPTURES/test_$n.jpg"
  rm -f "$raw" "$image"
  v4l2-ctl -d "$VIDEO" --stream-mmap=3 --stream-count=1 --stream-to="$raw"
  test "$(stat -c %s "$raw")" -eq "$((WIDTH * HEIGHT * 2))"
  ffmpeg -hide_banner -loglevel error -y -f rawvideo -pixel_format uyvy422 -video_size "${WIDTH}x${HEIGHT}" -i "$raw" -frames:v 1 -strict -2 "$image"
  "$ROOT/scripts/validate_image.py" "$image"
  echo "[PASS] frame $n captured and validated"
  sleep 1
done
"$ROOT/scripts/compare_frames.py" "$CAPTURES/test_001.jpg" "$CAPTURES/test_002.jpg"
"$ROOT/scripts/compare_frames.py" "$CAPTURES/test_002.jpg" "$CAPTURES/test_003.jpg"
echo "CAMERA TEST: PASS"
