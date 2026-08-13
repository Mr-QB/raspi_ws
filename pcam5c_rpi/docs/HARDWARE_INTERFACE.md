# Pcam 5C hardware interface checkpoint

The Pcam 5C was designed for FPGA boards and must not be assumed electrically or pinout compatible with a Raspberry Pi camera cable.

The observed software symptom is definitive: every available I2C bus, including the CSI camera mux channel `i2c-10`, has no responding device. Therefore OV5640 SCCB is not electrically reachable and a Device Tree overlay cannot fix this state.

## Required Pcam signals

From the Pcam 5C J1 reference pinout:

- MIPI CSI-2 lane 0 differential pair
- MIPI CSI-2 lane 1 differential pair
- MIPI CSI-2 clock differential pair
- SCCB `SCL` and `SDA`
- 3.3 V and ground
- `PWUP` (J1 pin 11), held high at 3.3 V to enable the OV5640

## Critical incompatibility

Pcam J1 pin 11 is `PWUP`; this position does not correspond to a Pi camera power-enable pin. In a straight-through connection it is not guaranteed to be high and may be connected to an unrelated Pi camera signal. The Pcam SCCB pins are also in different positions from the Pi camera connector.

Use a verified breakout/custom adapter with an explicit wiring table before proceeding. Once `i2cdetect -y 10` shows an address (normally `0x3c` for OV5640), return to Device Tree binding.
