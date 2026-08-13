# Manual actions

## [REQUIRED only if the restored known configuration still has no sensor]

1. Power the Raspberry Pi off completely.
2. Check Pcam 5C ribbon orientation and CSI connector latch.
3. Do **not** use a passive straight-through Pi camera ribbon as the final adapter. Pcam 5C J1 is not pin-compatible with Raspberry Pi CSI: Pcam J1 pin 11 is `PWUP`, while the corresponding Pi camera signal is `SCL`.
4. Use a verified custom/breakout adapter and route Pcam signals explicitly: MIPI clock pair, lane 0 pair, lane 1 pair, SCCB `SCL`, SCCB `SDA`, 3.3 V, and ground.
5. Drive Pcam J1 pin 11 (`PWUP`, sensor enable) high at 3.3 V. This is required before SCCB/I2C access; it is not a MIPI data lane.
6. Power the Pi on and rerun `./scripts/inspect_camera.sh`.

Reason: the completed scan found no I2C acknowledgement on any bus, including the camera mux bus `i2c-10`, while an incompatible `imx219` overlay was active. A previously installed Pcam 5C overlay has now been recovered and will be restored before requiring hardware intervention.

Reference: [Digilent Pcam 5C Reference Manual](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/39/Pcam_5C_RefManual_Web.pdf).

No physical action has been claimed as completed by this project.
