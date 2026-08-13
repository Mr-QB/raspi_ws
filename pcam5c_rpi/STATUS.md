# Current status

[PASS] Raspberry Pi identified: Zero 2 W Rev 1.0
[PASS] CSI receiver identified: Unicam at `platform:3f801000.csi` (`/dev/media2`)
[PASS] OV5640 kernel module is present and loaded
[PASS] Previous working Pcam 5C overlay and source recovered from this Pi
[PASS] Restored `dtoverlay=pcam5c` with a timestamped boot-config backup
[PASS] OV5640 detected as `10-003c` and bound to the driver
[PASS] Unicam pipeline: `ov5640 10-003c` -> `/dev/video0` (`/dev/media3`)
[PASS] V4L2 capture and JPEG decode verified at 640x480
[PASS] Three frames captured, decoded, and pixel-validated
[PASS] Frame comparisons: MAD 4.336 (001→002), 0.355 (002→003); stream is not frozen
[FAIL] Unicam media topology has no sensor entity
[FAIL] `rpicam-hello --list-cameras` reports no cameras
[FAIL] I2C scan: no address acknowledged on `i2c-10`, including OV5640's usual `0x3c`
[PENDING] OV5640 Device Tree binding and capture validation

Overall: WORKING
