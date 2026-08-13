#include "usb/winusb_device.hpp"
#include "ubst_protocol.h"
#include <iostream>
#include <vector>
#include <thread>
#include <chrono>

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "winusb.lib")

WinUsbDevice::WinUsbDevice(uint16_t vid, uint16_t pid)
    : vid_(vid), pid_(pid) {}

WinUsbDevice::~WinUsbDevice() {
    close_device();
}

std::wstring WinUsbDevice::find_device_path() {
    HDEVINFO device_info = SetupDiGetClassDevsW(
        &GUID_DEVINTERFACE_USB_BULK_GADGET,
        NULL,
        NULL,
        DIGCF_PRESENT | DIGCF_DEVICEINTERFACE
    );

    if (device_info == INVALID_HANDLE_VALUE) {
        // Fallback: query all USB device interfaces
        device_info = SetupDiGetClassDevsW(
            NULL,
            L"USB",
            NULL,
            DIGCF_PRESENT | DIGCF_ALLCLASSES
        );
    }

    if (device_info == INVALID_HANDLE_VALUE) {
        return L"";
    }

    SP_DEVICE_INTERFACE_DATA interface_data;
    interface_data.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);

    std::wstring found_path = L"";

    for (DWORD index = 0; SetupDiEnumDeviceInterfaces(device_info, NULL, &GUID_DEVINTERFACE_USB_BULK_GADGET, index, &interface_data); ++index) {
        DWORD detail_size = 0;
        SetupDiGetDeviceInterfaceDetailW(device_info, &interface_data, NULL, 0, &detail_size, NULL);

        if (detail_size == 0) continue;

        std::vector<BYTE> detail_buf(detail_size);
        PSP_DEVICE_INTERFACE_DETAIL_DATA_W detail_data = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_W>(detail_buf.data());
        detail_data->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);

        if (SetupDiGetDeviceInterfaceDetailW(device_info, &interface_data, detail_data, detail_size, NULL, NULL)) {
            found_path = detail_data->DevicePath;
            break;
        }
    }

    SetupDiDestroyDeviceInfoList(device_info);
    return found_path;
}

bool WinUsbDevice::open_device() {
    close_device();

    std::wstring device_path = find_device_path();
    if (device_path.empty()) {
        std::wcerr << L"[WinUsbDevice] USB Bulk Gadget device interface not found." << std::endl;
        return false;
    }

    std::wcout << L"[WinUsbDevice] Found device: " << device_path << std::endl;

    h_device_ = CreateFileW(
        device_path.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED,
        NULL
    );

    if (h_device_ == INVALID_HANDLE_VALUE) {
        std::cerr << "[WinUsbDevice] CreateFile failed, error code: " << GetLastError() << std::endl;
        return false;
    }

    if (!WinUsb_Initialize(h_device_, &h_winusb_)) {
        std::cerr << "[WinUsbDevice] WinUsb_Initialize failed, error code: " << GetLastError() << std::endl;
        CloseHandle(h_device_);
        h_device_ = INVALID_HANDLE_VALUE;
        return false;
    }

    USB_INTERFACE_DESCRIPTOR iface_desc;
    if (WinUsb_QueryInterfaceSettings(h_winusb_, 0, &iface_desc)) {
        for (UCHAR i = 0; i < iface_desc.bNumEndpoints; ++i) {
            WINUSB_PIPE_INFORMATION pipe_info;
            if (WinUsb_QueryPipe(h_winusb_, 0, i, &pipe_info)) {
                if (pipe_info.PipeType == UsbdPipeTypeBulk) {
                    if (USB_ENDPOINT_DIRECTION_IN(pipe_info.PipeId)) {
                        bulk_in_pipe_id_ = pipe_info.PipeId;
                        std::cout << "[WinUsbDevice] Found Bulk IN Pipe ID: 0x" << std::hex << (int)bulk_in_pipe_id_ << std::dec << std::endl;
                    } else if (USB_ENDPOINT_DIRECTION_OUT(pipe_info.PipeId)) {
                        bulk_out_pipe_id_ = pipe_info.PipeId;
                        std::cout << "[WinUsbDevice] Found Bulk OUT Pipe ID: 0x" << std::hex << (int)bulk_out_pipe_id_ << std::dec << std::endl;
                    }
                }
            }
        }
    }

    // Set default timeout policies
    ULONG timeout_ms = 3000;
    WinUsb_SetPipePolicy(h_winusb_, bulk_in_pipe_id_, PIPE_TRANSFER_TIMEOUT, sizeof(timeout_ms), &timeout_ms);

    is_connected_.store(true);
    std::cout << "[WinUsbDevice] WinUSB initialization successful." << std::endl;
    return true;
}

void WinUsbDevice::close_device() {
    is_connected_.store(false);
    if (h_winusb_ != NULL) {
        WinUsb_Free(h_winusb_);
        h_winusb_ = NULL;
    }
    if (h_device_ != INVALID_HANDLE_VALUE) {
        CloseHandle(h_device_);
        h_device_ = INVALID_HANDLE_VALUE;
    }
}

bool WinUsbDevice::read_packet(std::vector<uint8_t>& header_buf, std::vector<uint8_t>& payload_buf, uint64_t& timestamp_us, DWORD timeout_ms) {
    if (!is_connected_.load() || h_winusb_ == NULL) return false;

    ULONG timeout = timeout_ms;
    WinUsb_SetPipePolicy(h_winusb_, bulk_in_pipe_id_, PIPE_TRANSFER_TIMEOUT, sizeof(timeout), &timeout);

    PacketHeader header{};
    ULONG bytes_read = 0;

    OVERLAPPED ov{};
    ov.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

    BOOL res = WinUsb_ReadPipe(h_winusb_, bulk_in_pipe_id_, reinterpret_cast<PUCHAR>(&header), sizeof(header), &bytes_read, &ov);
    if (!res) {
        if (GetLastError() == ERROR_IO_PENDING) {
            DWORD wait_res = WaitForSingleObject(ov.hEvent, timeout_ms);
            if (wait_res == WAIT_OBJECT_0) {
                GetOverlappedResult(h_device_, &ov, &bytes_read, FALSE);
            } else {
                WinUsb_AbortPipe(h_winusb_, bulk_in_pipe_id_);
                CloseHandle(ov.hEvent);
                return false;
            }
        } else {
            CloseHandle(ov.hEvent);
            return false;
        }
    }
    CloseHandle(ov.hEvent);

    if (bytes_read != sizeof(header)) {
        return false;
    }

    if (header.magic != UBST_MAGIC) {
        std::cerr << "[WinUsbDevice] Error: Invalid Magic 0x" << std::hex << header.magic << " (expected 0x" << UBST_MAGIC << ")" << std::dec << std::endl;
        return false;
    }

    timestamp_us = header.timestamp_us;
    payload_buf.resize(header.payload_length);

    if (header.payload_length > 0) {
        OVERLAPPED ov_payload{};
        ov_payload.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

        res = WinUsb_ReadPipe(h_winusb_, bulk_in_pipe_id_, payload_buf.data(), header.payload_length, &bytes_read, &ov_payload);
        if (!res) {
            if (GetLastError() == ERROR_IO_PENDING) {
                DWORD wait_res = WaitForSingleObject(ov_payload.hEvent, timeout_ms);
                if (wait_res == WAIT_OBJECT_0) {
                    GetOverlappedResult(h_device_, &ov_payload, &bytes_read, FALSE);
                } else {
                    WinUsb_AbortPipe(h_winusb_, bulk_in_pipe_id_);
                    CloseHandle(ov_payload.hEvent);
                    return false;
                }
            } else {
                CloseHandle(ov_payload.hEvent);
                return false;
            }
        }
        CloseHandle(ov_payload.hEvent);

        if (bytes_read != header.payload_length) {
            return false;
        }
    }

    return true;
}

void WinUsbDevice::start_receive_loop(const PacketCallback& callback) {
    running_.store(true);
    std::vector<uint8_t> header_buf(sizeof(PacketHeader));
    std::vector<uint8_t> payload_buf;
    uint64_t timestamp_us = 0;

    while (running_.load()) {
        if (!is_connected_.load()) {
            std::cout << "[WinUsbDevice] Waiting for Pi USB Bulk device..." << std::endl;
            if (!open_device()) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
                continue;
            }
        }

        if (read_packet(header_buf, payload_buf, timestamp_us, 2000)) {
            callback(header_buf.data(), payload_buf.data(), static_cast<uint32_t>(payload_buf.size()), timestamp_us);
        } else {
            // Check if connection was lost
            DWORD err = GetLastError();
            if (err == ERROR_DEVICE_NOT_CONNECTED || err == ERROR_FILE_NOT_FOUND) {
                std::cerr << "[WinUsbDevice] Device disconnected. Reconnecting..." << std::endl;
                close_device();
            }
        }
    }

    close_device();
}
