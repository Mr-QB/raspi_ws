# Configuration changes

## System

- Model: Raspberry Pi Zero 2 W Rev 1.0
- OS: Raspbian GNU/Linux 13 (trixie)
- Kernel: 6.18.34+rpt-rpi-v7 (armv7l)
- Camera: Digilent Pcam 5C / OV5640 / MIPI CSI-2

## Recovered previous Pcam 5C configuration

The Pi retains a matching, compiled overlay at `/boot/firmware/overlays/pcam5c.dtbo`, source at `device_tree/pcam5c-overlay.dts`, and module autoload at `/etc/modules-load.d/pcam5c.conf`.

It configures `ovti,ov5640@0x3c`, CSI1 / 2 lanes, 12 MHz XCLK, and `cam1_reg` supplies. SHA-256 of recovered `.dtbo`: `e0fb68296fb8d441a7d51715e161ab52d1c1d8e6cdc6c1972679bdfa09ac37e5`.

## Files modified

Before restoration: `/boot/firmware/config.txt` has `dtoverlay=imx219`.

Applied change on 2026-08-11 16:27:00 +07:00: replaced only `dtoverlay=imx219` with `dtoverlay=pcam5c`.

Backup: `/boot/firmware/config.txt.backup_pcam5c_restore_20260811_162700` (SHA-256 `4b098dc7b0b2ec511635d134650eb813fbe131ee36c6e1747fff9d5dd558d0ab`).

After: `/boot/firmware/config.txt` SHA-256 `f6275cd2dab9959001dd3461a41a6ef90484c1320ad977cfac252ac6d4658d79`.

Reason: restore the previously installed Pcam 5C overlay. A reboot is required for the overlay to apply.

## Packages verified

`i2c-tools` and `python3-pil` were already installed. No package was installed or upgraded. An `apt-get update` attempt could not resolve the configured Raspberry Pi repositories; cached package metadata was used and unchanged.

## Bundled kernel module

`kernel_modules/6.18.34+rpt-rpi-v7/ov5640.ko` was copied from the known working Pi. SHA-256: `cb159d1222db85589977b525c3c0d90d7f20b5d45db6057b3616b3466db7b4b1`.

Use `scripts/install_kernel_module.sh` only on the matching kernel. It installs the module, runs `depmod`, enables `/etc/modules-load.d/pcam5c.conf`, and loads the module.

## Known limitations

`rpicam-hello` does not enumerate this custom OV5640 setup. The verified capture backend is V4L2/Unicam: `/dev/media3`, `/dev/video0`, UYVY 640x480. `rpicam` is not used by the automated test.

## Working capture command

```bash
cd /home/pi/dev/pcam5c_rpi
./scripts/camera_test.sh
```

The script captures one UYVY frame at a time from `/dev/video0`, converts it to JPEG with `ffmpeg`, decodes and validates it with Pillow, then compares three JPEG frames.
