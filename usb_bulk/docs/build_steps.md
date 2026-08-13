# Build Steps

## 1. Building on Raspberry Pi (Linux)

Deploy the USB module under `/home/pi/dev/usb_bulk`. Keep generated build output out of source control.

### 1.1 Prerequisites
```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake g++ rpicam-apps
```

### 1.2 Setup Gadget & Build Daemon
```bash
# 1. Setup ConfigFS and FunctionFS
sudo /home/pi/dev/usb_bulk/pi_gadget/setup_gadget.sh

# 2. Build C++ Daemon
cd /home/pi/dev/usb_bulk/pi_gadget
mkdir -p build && cd build
cmake ..
make -j2
```

---

## 2. Building on Windows 11 Host

### 2.1 Option A: Visual Studio 2022
1. Open `usb_bulk/windows_host/usb_bulk_host.sln` in Visual Studio 2022.
2. Select **Release** | **x64** configuration.
3. Click **Build Solution** (`Ctrl+Shift+B`).
4. Output binary is placed in the selected build directory (for example, `usb_bulk/build/windows_host/Release/usb_bulk_host.exe`).

### 2.2 Option B: CMake Command Line
```powershell
cmake -B usb_bulk/build/windows_host -S usb_bulk/windows_host -G "Visual Studio 17 2022" -A x64
cmake --build usb_bulk/build/windows_host --config Release
```
