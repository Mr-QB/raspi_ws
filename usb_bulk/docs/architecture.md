# Architecture Documentation: USB Bulk Stream Transport (UBST)

## 1. Overview

The **USB Bulk Stream Transport (UBST)** system establishes a custom, high-speed USB 2.0 Bulk transfer connection between a Linux USB Gadget (Raspberry Pi Zero 2 W) and a Windows 11 Host using native WinUSB.

Unlike standard UVC (USB Video Class) or CDC-ACM drivers, UBST is a custom low-overhead protocol designed for reliable, unformatted streaming of video feeds, raw data streams, or large file transfers directly over USB Bulk endpoints.

```
+-------------------------------------------------------------+
|                      Raspberry Pi Zero 2 W                  |
|                                                             |
|  [Phase 1: "Hello World"]                                   |
|  [Phase 2: test.h264 file stream]                           |
|  [Phase 3: rpicam-vid stdout stream]                        |
|                         │                                   |
|                         ▼                                   |
|            /opt/usb-bulk-test/usb_bulk_gadget               |
|                         │                                   |
|                         ▼                                   |
|               FunctionFS (/dev/ffs/usb-bulk)                |
|                         │                                   |
|                         ▼                                   |
|             USB Bulk IN Endpoint (0x81)                     |
+-------------------------│-----------------------------------+
                          │ USB 2.0 High Speed (480 Mbps)
                          ▼
+-------------------------------------------------------------+
|                     Windows 11 Host                         |
|                                                             |
|             WinUSB Interface (winusb.sys)                   |
|                         │                                   |
|                         ▼                                   |
|         usb_bulk/windows_host/usb_bulk_host.exe             |
|                         │                                   |
|                         ▼                                   |
|             - Phase 1: Output "Hello World"                 |
|             - Phase 2: Save stream.h264 & verify SHA256    |
|             - Phase 3: Save valid H264 for ffplay/VLC       |
+-------------------------------------------------------------+
```

---

## 2. Wire Protocol

Each transaction transmitted over Bulk IN consists of a fixed 16-byte header followed by variable payload bytes.

### 2.1 Packet Format

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                     Magic (0x55425354 - "UBST")               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Payload Length                         |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                         Timestamp Microseconds                |
|                              (uint64_t)                       |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                        Payload Data ...                       |
|                     (0 to 65,536 bytes)                       |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

- **Magic**: `0x55425354` (`"UBST"` in Little-Endian byte order).
- **Payload Length**: Size of payload in bytes (0 to 65,536).
- **Timestamp Microseconds**: 64-bit microsecond counter (`CLOCK_MONOTONIC` on Linux).
- **Payload**: Raw payload bytes without modification.

---

## 3. Component Details

### 3.1 Pi Device (`usb_bulk/pi_gadget`)
- **ConfigFS & FunctionFS**: Sets up USB gadget configuration dynamically at `/sys/kernel/config/usb_gadget/ubst_gadget` and mounts FunctionFS at `/dev/ffs/usb-bulk`.
- **EP0 Event Loop**: Monitors USB bus lifecycle events (`FUNCTIONFS_ENABLE`, `FUNCTIONFS_DISABLE`, `FUNCTIONFS_UNBIND`) to manage reconnect state without crashing.
- **Bulk IN Streamer**: Reads data chunks up to 64 KB and writes header + payload atomically using `writev()`.

### 3.2 Windows Host (`usb_bulk/windows_host`)
- **WinUSB Interface**: Uses Windows `winusb.sys` driver via `SetupDi` device interface enumeration matching GUID `{1350A41D-E593-41A4-9B16-F3316715F5C0}`.
- **Overlapped I/O**: Performs asynchronous `WinUsb_ReadPipe` transfers to maximize USB Bulk pipe throughput.
- **SHA256 & Benchmarking**: Uses Windows CNG Cryptography API (`bcrypt.lib`) to compute checksums and measures transfer throughput in MB/s.
