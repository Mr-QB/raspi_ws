# Digilent Pcam 5C on Raspberry Pi Zero 2 W

Reproducible bring-up for Digilent Pcam 5C (OV5640, two-lane MIPI CSI-2) on Raspbian 13 / kernel `6.18.34+rpt-rpi-v7`.

For a concise migration checklist, read `NEW_DEVICE_SETUP.md` first.

## 1. Hardware connection

Use the previously working Pcam adapter/cabling. Pcam 5C needs MIPI clock, two data lanes, SCCB SCL/SDA, 3.3 V, ground, and `PWUP` high. See `docs/HARDWARE_INTERFACE.md`; do not substitute a passive straight-through camera ribbon without verifying its routing.

## 2. Software prerequisites

`v4l2-ctl`, `media-ctl`, `ffmpeg`, `i2c-tools`, and `python3-pil` are required. The Pi already has them installed.

## 3. Device Tree and configuration

The working overlay is `pcam5c` at `/boot/firmware/overlays/pcam5c.dtbo`; source and binary are retained in `device_tree/`. It binds `ovti,ov5640@0x3c` to CSI1 with two lanes and a 12 MHz XCLK.

`/boot/firmware/config.txt` uses:

```text
dtoverlay=pcam5c
```

The replaced IMX219 configuration is backed up as documented in `CONFIG_CHANGES.md`.

## 4. Reboot requirement

Every edit to the boot overlay line requires a reboot. After reboot, confirm `i2cdetect -y 10` shows `UU` at `0x3c` and `media-ctl -d /dev/media3 -p` shows the OV5640-to-Unicam link.

## 5. Detect camera

```bash
cd /home/pi/dev/pcam5c_rpi
./scripts/inspect_camera.sh
```

Expected topology: `ov5640 10-003c` -> `unicam-image` -> `/dev/video0`, in `/dev/media3`.

## 6. Capture and validate

```bash
./scripts/camera_test.sh
```

This captures three UYVY 640x480 frames through V4L2, stores raw/JPEG files under `captures/`, validates JPEG decode and pixels, and compares consecutive frames for a frozen stream.

## 7. Troubleshooting

- If `0x3c` is absent: use `MANUAL_ACTIONS.md`; inspect power, SCCB and `PWUP`.
- If `rpicam-hello` reports no camera: expected for this custom driver setup; use the V4L2 test above.
- If `camera_test.sh` flags near-dark frames: illuminate the target and rerun. The test distinguishes near-dark structured frames from uniform black frames.
