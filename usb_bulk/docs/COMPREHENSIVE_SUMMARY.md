# BÁO CÁO CHI TIẾT DỰ ÁN USB BULK TRANSPORT POC
*(Raspberry Pi Zero 2 W <-> Windows 11 Host)*

---

## 1. TỔNG QUAN DỰ ÁN & MỤC TIÊU

Dự án này xây dựng một giải pháp **USB Bulk Transport Proof-of-Concept (POC)** để truyền dữ liệu trực tiếp giữa **Raspberry Pi Zero 2 W** (chạy Linux USB Gadget mode) và máy chủ **Windows 11 Host**.

### Mục tiêu chính:
- **Giao thức tùy chỉnh (Custom Bulk Protocol)**: Không dùng UVC (USB Video Class), không dùng CDC ACM (Virtual Serial), không dùng RNDIS (Ethernet).
- **Mục đích cuối cùng**: Truyền stream H.264 Annex-B liên tục từ camera Pi về Windows với độ trễ cực thấp.
- **Bảo toàn các dịch vụ Gadget hiện có**: Không ngắt hoặc hỏng hệ thống kết nối RNDIS USB SSH (`10.12.194.1`) và CDC-ACM serial (`/dev/ttyGS0`) đã cài đặt sẵn trên Pi.
- **Phía Windows Host**: Sử dụng mã **Python 64-bit với `ctypes`** gọi trực tiếp các thư viện Win32 C API (`winusb.dll`, `setupapi.dll`, `kernel32.dll`), **không yêu cầu biên dịch file `.exe`**.

---

## 2. CÁC VẤN ĐỀ KỸ THUẬT ĐÃ PHÁT HIỆN & GIẢI PHÁP TỐI ƯU

| Vấn đề phát hiện | Nguyên nhân gốc rễ | Giải pháp đã thực thi |
| :--- | :--- | :--- |
| **DWC2 OTG không hoạt động ở Peripheral Mode** | File `/boot/firmware/config.txt` chứa `dtoverlay=dwc2,dr_mode=host` khiến phần cứng OTG DWC2 bị ép chạy Host mode. | Đã sửa file `/boot/firmware/config.txt` giữ nguyên `dtoverlay=dwc2,dr_mode=peripheral`, reboot Pi để kích hoạt UDC controller `3f980000.usb`. |
| **Linux FunctionFS báo lỗi `ESRCH` (No such process)** | Thứ tự gọi trong Linux FunctionFS contract bị vi phạm: Symlink `configs/c.1/ffs.usb_bulk` được tạo *trước khi* daemon ghi Descriptor vào `/dev/ffs/usb-bulk/ep0`. | Cập nhật `setup_gadget.sh` và `ffs_device.cpp` tuân thủ đúng thứ tự: Mở `ep0` -> Ghi Descriptors & Strings -> Symlink `ffs.usb_bulk` -> Write UDC. |
| **Linux Kernel từ chối MS OS Descriptor** | Lỗi `bcdVersion must be 0x0100, stored in Little Endian order` trong FunctionFS kernel parser. | Sửa `bcdVersion = htole16(0x0100)` trong struct `usb_os_desc_header`. |
| **Windows không tự nhận diện driver WinUSB** | Trường `bFirstInterfaceNumber` trong `os_compat` bị gán bằng `0` thay vì khớp với số Interface của composite device (Interface `#4`). | Sửa `descs.os_compat.bFirstInterfaceNumber = 4` giúp Windows 10/11 tự động bind `winusb.sys` vào Interface 4 (`MI_04`). |
| **Ghi file sysfs/configfs trong C++ bị im lặng thất bại** | `std::ofstream` thực hiện thao tác seek/buffer tự động vốn không được hỗ trợ bởi các tập tin ảo ConfigFS. | Chuyển toàn bộ thao tác ghi UDC sang hàm POSIX C chuẩn `::open()` và `::write()`. |
| **Lỗi xén con trỏ 64-bit trong Python ctypes trên Windows** | Khi gọi SetupAPI & Kernel32 trong Python 64-bit mà không khai báo `.argtypes` và `.restype`, địa chỉ con trỏ 64-bit bị xén thành `int` 32-bit. | Khai báo tường minh toàn bộ tham số và kiểu trả về cho `SetupDiGetClassDevsW`, `CreateFileW`, `WinUsb_Initialize`, `WinUsb_ReadPipe`... |

---

## 3. KIẾN TRÚC GIAO THỨC & DỮ LIỆU (PROTOCOL SPECIFICATION)

### Wire Protocol Header (16 Bytes - `#pragma pack(push, 1)`)
Mọi gói tin gửi qua USB Bulk IN Endpoint (`0x81`) đều được bọc bởi header 16-byte:

```cpp
struct PacketHeader {
    uint32_t magic;           // UBST_MAGIC = 0x55425354 ("UBST" in Little-Endian)
    uint32_t payload_length;  // Độ dài dữ liệu theo sau (bytes)
    uint64_t timestamp_us;    // Monotonic timestamp tính theo microseconds
};
```

### Các Phase Truyền Dữ Liệu:
1. **Phase 1 ("Hello World" POC)**: Daemon trên Pi liên tục phát gói tin chuỗi ASCII `"Hello World from Pi Zero 2 W!"` kèm timestamp. Phía Windows Python client nhận và giải mã hiển thị.
2. **Phase 2 (File Stream & Speed/Integrity Benchmark)**: Daemon phát file dữ liệu (`test.h264`). Phía Windows Python client nhận, đo tốc độ truyền dữ liệu (MB/s) và tính SHA256 checksum đối chiếu khớp 100% với Pi.
3. **Phase 3 (Live Camera Stream)**: Daemon đọc trực tiếp stream H.264 stdout từ lệnh `rpicam-vid --codec h264 --inline -o -` và đóng gói chuyển qua USB Bulk Endpoint.

---

## 4. DANH SÁCH FILE VÀ CẤU TRÚC MÃ NGUỒN

### Core Project Files (Trong Workspace):
- `usb_bulk/shared/protocol/include/ubst_protocol.h`: Định nghĩa hằng số `UBST_MAGIC` và header 16-byte dùng chung.
- `usb_bulk/pi_gadget/src/usb/ffs_device.cpp`: FunctionFS, descriptor WinUSB, sự kiện `ep0` và truyền gói bằng `writev()`.
- `usb_bulk/pi_gadget/src/camera/stream_source.cpp`: Nguồn dữ liệu Hello World, file và camera `rpicam-vid`.
- `usb_bulk/pi_gadget/src/main.cpp`: Điểm vào điều khiển các phase stream.
- `usb_bulk/pi_gadget/setup_gadget.sh`: Thiết lập ConfigFS và mount FunctionFS.
- `usb_bulk/windows_host/winusb_host.py`: Client Python WinUSB trên Windows.
- `usb_bulk/windows_host/driver/usb_bulk_gadget.inf`: INF WinUSB cho thiết bị USB.

### Helper Scripts (Trong Scratch Artifacts):
- [deploy_to_pi.py](file:///C:/Users/admin/.gemini/antigravity-ide/brain/bab9cbac-004a-4e4a-9b03-ed10e7fad2f8/scratch/deploy_to_pi.py): Tự động upload mã nguồn từ Windows sang Pi qua SFTP và gọi `cmake` & `make` biên dịch trên Pi.
- [pi_ssh.py](file:///C:/Users/admin/.gemini/antigravity-ide/brain/bab9cbac-004a-4e4a-9b03-ed10e7fad2f8/scratch/pi_ssh.py): Helper thực thi lệnh SSH từ xa lên Pi với encoding UTF-8.
- [test_runner.py](file:///C:/Users/admin/.gemini/antigravity-ide/brain/bab9cbac-004a-4e4a-9b03-ed10e7fad2f8/scratch/test_runner.py): Kịch bản kiểm thử tự động toàn bộ Phase 1 và Phase 2 end-to-end.

---

## 5. HƯỚNG DẪN VẬN HÀNH VÀ KICK-OFF TEST

### 1. Chạy Bộ Test Tự Động End-to-End (Phase 1 & Phase 2)
Mở PowerShell trên Windows và chạy lệnh:
```powershell
python C:\Users\admin\.gemini\antigravity-ide\brain\bab9cbac-004a-4e4a-9b03-ed10e7fad2f8\scratch\test_runner.py
```

### 2. Chạy Thủ Công Trên Windows Host
```powershell
# Chạy nhận gói tin Phase 1 ("Hello World")
python usb_bulk/windows_host/winusb_host.py --phase1

# Chạy nhận file Phase 2 (Lưu file stream và đo tốc độ MB/s)
python usb_bulk/windows_host/winusb_host.py --phase2 output.h264
```
