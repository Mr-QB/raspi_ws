# USB Descriptors & WinUSB Auto-Binding

## 1. Standard USB Descriptors

The USB Bulk Transport device presents custom vendor-specific descriptors:

- **Vendor ID (VID)**: `0x1D6B` (Linux Foundation)
- **Product ID (PID)**: `0x0105` (Multifunction Composite Gadget)
- **Device Class**: `0x00` (Vendor-specific at interface level)
- **Interface Class**: `0xFF` (Vendor Specific)
- **Interface SubClass**: `0x00`
- **Interface Protocol**: `0x00`

### 1.1 Endpoint Configuration

| Endpoint | Direction | Type | Max Packet Size (FS) | Max Packet Size (HS) |
| :--- | :--- | :--- | :--- | :--- |
| **0x81** | IN (Device -> Host) | Bulk | 64 bytes | 512 bytes |
| **0x02** | OUT (Host -> Device) | Bulk | 64 bytes | 512 bytes |

---

## 2. Microsoft OS 2.0 Descriptors (WinUSB Auto-Detection)

To enable automatic WinUSB driver installation on Windows 10 and Windows 11 without signed driver files or INF installation, the device returns Microsoft OS Descriptors via FunctionFS `ep0`.

### 2.1 Descriptors Structure in FunctionFS

```cpp
struct OsDescHeader {
    uint8_t interface = 0;
    uint32_t dwLength = sizeof(OsDescHeader) + sizeof(OsCompatDesc);
    uint16_t bcdVersion = 0x0100; // OS Descriptor v1.0
    uint16_t wIndex = 0x0004;     // Extended Compat ID Index
    uint8_t bCount = 1;
    uint8_t reserved = 0;
    
    // Compatible ID Payload
    struct OsCompatDesc {
        uint8_t bFirstInterfaceNumber = 0;
        uint8_t reserved1 = 1;
        uint8_t compatibleID[8] = {'W','I','N','U','S','B', 0, 0};
        uint8_t subCompatibleID[8] = {0};
        uint8_t reserved2[6] = {0};
    } compat;
};
```

When Windows queries `bRequest = 0xCD` (Vendor Code) with `wIndex = 0x0004`, FunctionFS automatically returns the Compatible ID `"WINUSB"`. Windows then binds `winusb.sys` automatically and assigns the Device Interface GUID `{1350A41D-E593-41A4-9B16-F3316715F5C0}`.
