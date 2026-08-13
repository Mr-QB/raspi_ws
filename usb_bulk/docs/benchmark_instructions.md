# Benchmark & Verification Instructions

## Phase 1: Continuous "Hello World" Test

### 1. Start Pi Daemon (Phase 1)
```bash
sudo /home/pi/dev/usb_bulk/pi_gadget/build/usb_bulk_gadget --phase 1
```

### 2. Run Windows Host Receiver
```powershell
.\usb_bulk\build\windows_host\Release\usb_bulk_host.exe --phase1
```

**Expected Result**:
Windows console outputs `Hello World` continuously.

---

## Phase 2: 1GB File Transfer & SHA256 Verification

### 1. Generate 1GB Test File on Pi
```bash
sudo dd if=/dev/urandom of=/opt/usb-bulk-test/test.h264 bs=1M count=1000
sha256sum /opt/usb-bulk-test/test.h264
```

### 2. Start Pi File Streamer (Phase 2)
```bash
sudo /home/pi/dev/usb_bulk/pi_gadget/build/usb_bulk_gadget --phase 2 /home/pi/dev/test.h264
```

### 3. Run Windows Receiver
```powershell
.\usb_bulk\build\windows_host\Release\usb_bulk_host.exe --phase2 stream.h264
```

**Expected Result**:
- File is saved to `stream.h264` on Windows.
- Console displays total MB received and transfer rate (MB/s).
- Console prints computed SHA256 checksum matching the Pi SHA256.

---

## Phase 3: Live Video Stream Verification (`rpicam-vid`)

### 1. Start Live Camera Feed on Pi (Phase 3)
```bash
sudo /home/pi/dev/usb_bulk/pi_gadget/build/usb_bulk_gadget --phase 3
```

### 2. Receive Live Stream on Windows
```powershell
.\usb_bulk\build\windows_host\Release\usb_bulk_host.exe --phase3 live_stream.h264
```

### 3. Open Video in VLC or ffplay
```powershell
ffplay -i live_stream.h264
# OR open live_stream.h264 directly in VLC
```

**Expected Result**:
Smooth video playback without byte corruption or stream artifacts.
