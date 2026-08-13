#ifndef WINUSB_DEVICE_HPP
#define WINUSB_DEVICE_HPP

#include <windows.h>
#include <winusb.h>
#include <setupapi.h>
#include <initguid.h>
#include <string>
#include <vector>
#include <functional>
#include <atomic>
#include <cstdint>

// Default Device Interface GUID for custom WinUSB Gadget
// {1350A41D-E593-41A4-9B16-F3316715F5C0}
DEFINE_GUID(GUID_DEVINTERFACE_USB_BULK_GADGET,
    0x1350a41d, 0xe593, 0x41a4, 0x9b, 0x16, 0xf3, 0x31, 0x67, 0x15, 0xf5, 0xc0);

class WinUsbDevice {
public:
    using PacketCallback = std::function<void(const uint8_t* header_bytes, const uint8_t* payload, uint32_t payload_len, uint64_t timestamp_us)>;

    WinUsbDevice(uint16_t vid = 0x1d6b, uint16_t pid = 0x0105);
    ~WinUsbDevice();

    bool open_device();
    void close_device();

    bool is_connected() const { return is_connected_.load(); }
    void stop() { running_.store(false); }

    // Synchronously reads a single packet (header + payload)
    bool read_packet(std::vector<uint8_t>& header_buf, std::vector<uint8_t>& payload_buf, uint64_t& timestamp_us, DWORD timeout_ms = 5000);

    // Continuous read loop with callback for incoming packets and automatic reconnect handling
    void start_receive_loop(const PacketCallback& callback);

private:
    uint16_t vid_;
    uint16_t pid_;
    HANDLE h_device_{ INVALID_HANDLE_VALUE };
    WINUSB_INTERFACE_HANDLE h_winusb_{ NULL };
    UCHAR bulk_in_pipe_id_{ 0x81 };
    UCHAR bulk_out_pipe_id_{ 0x02 };

    std::atomic<bool> is_connected_{ false };
    std::atomic<bool> running_{ false };

    std::wstring find_device_path();
};

#endif // WINUSB_DEVICE_HPP
