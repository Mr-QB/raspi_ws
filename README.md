# USB Bulk Stream Transport

Repository for streaming Raspberry Pi camera or file data to a Windows host over a custom USB Bulk/WinUSB transport.

## Layout

```text
usb_bulk/
  pi_gadget/           Raspberry Pi FunctionFS gadget and camera stream source
  windows_host/         Windows WinUSB receiver and driver INF
  shared/protocol/      Wire-protocol header shared by device and host
  docs/                 Architecture, build, benchmark, and descriptor notes
  build/                Local generated USB build output; excluded from Git and SFTP sync
tools/
  camera/              Camera utility scripts
  imu/                 IMU drivers, calibration script, and calibration data
artifacts/
  camera-captures/     Local raw captures; excluded from Git and SFTP sync
scratch/               Experiments and legacy placeholders
```

See [Build steps](usb_bulk/docs/build_steps.md) for the two build targets and [architecture](usb_bulk/docs/architecture.md) for the transport design.
