#include "usb/ffs_device.hpp"
#include <linux/usb/functionfs.h>
#include <linux/usb/ch9.h>
#include <endian.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/uio.h>
#include <sys/stat.h>
#include <cstring>
#include <cstdint>
#include <iostream>
#include <fstream>
#include <chrono>
#include <cerrno>

struct __attribute__((packed)) usb_os_desc_ext_compat {
    uint8_t bFirstInterfaceNumber;
    uint8_t Reserved1;
    char CompatibleID[8];
    char SubCompatibleID[8];
    uint8_t Reserved2[6];
};

struct __attribute__((packed)) FfsDescriptorsV2 {
    struct usb_functionfs_descs_head_v2 header;
    uint32_t fs_count;
    uint32_t hs_count;
    uint32_t ms_os_count;

    // Full Speed
    struct usb_interface_descriptor fs_intf;
    struct usb_endpoint_descriptor fs_source; // Bulk IN
    struct usb_endpoint_descriptor fs_sink;   // Bulk OUT

    // High Speed
    struct usb_interface_descriptor hs_intf;
    struct usb_endpoint_descriptor hs_source; // Bulk IN
    struct usb_endpoint_descriptor hs_sink;   // Bulk OUT

    // MS OS Descriptors
    struct usb_os_desc_header os_header;
    struct usb_os_desc_ext_compat os_compat;
};

struct __attribute__((packed)) FfsStrings {
    struct usb_functionfs_strings_head header;
    struct {
        uint16_t code;
        char str1[sizeof("USB Bulk Transport")];
    } __attribute__((packed)) lang0;
};

FFSDevice::FFSDevice(std::string ffs_path)
    : ffs_path_(std::move(ffs_path)) {}

FFSDevice::~FFSDevice() {
    close();
}

bool FFSDevice::init() {
    std::string ep0_path = ffs_path_ + "/ep0";
    ep0_fd_ = ::open(ep0_path.c_str(), O_RDWR);
    if (ep0_fd_ < 0) {
        std::cerr << "[FFSDevice] Failed to open " << ep0_path << ": " << strerror(errno) << std::endl;
        return false;
    }

    if (!write_descriptors()) {
        std::cerr << "[FFSDevice] Failed to write descriptors to ep0" << std::endl;
        ::close(ep0_fd_);
        ep0_fd_ = -1;
        return false;
    }

    // Link function to configuration after descriptors are written
    std::string target = "/sys/kernel/config/usb_gadget/pi_composite/functions/ffs.usb_bulk";
    std::string link_path = "/sys/kernel/config/usb_gadget/pi_composite/configs/c.1/ffs.usb_bulk";
    if (::access(link_path.c_str(), F_OK) != 0) {
        ::symlink(target.c_str(), link_path.c_str());
    }

    bind_udc();

    std::string ep1_path = ffs_path_ + "/ep1";
    ep1_fd_ = ::open(ep1_path.c_str(), O_RDWR);
    if (ep1_fd_ < 0) {
        std::cerr << "[FFSDevice] Failed to open " << ep1_path << ": " << strerror(errno) << std::endl;
        ::close(ep0_fd_);
        ep0_fd_ = -1;
        return false;
    }

    std::string ep2_path = ffs_path_ + "/ep2";
    ep2_fd_ = ::open(ep2_path.c_str(), O_RDWR);
    if (ep2_fd_ < 0) {
        std::cerr << "[FFSDevice] Warning: Could not open ep2 (Bulk OUT): " << strerror(errno) << std::endl;
    }

    running_.store(true);
    ep0_thread_ = std::thread(&FFSDevice::ep0_event_loop, this);

    std::cout << "[FFSDevice] Initialized successfully. Bound UDC." << std::endl;
    return true;
}

bool FFSDevice::write_descriptors() {
    FfsDescriptorsV2 descs{};

    descs.header.magic = htole32(FUNCTIONFS_DESCRIPTORS_MAGIC_V2);
    descs.header.length = htole32(sizeof(descs));
    descs.header.flags = htole32(FUNCTIONFS_HAS_FS_DESC | FUNCTIONFS_HAS_HS_DESC | FUNCTIONFS_HAS_MS_OS_DESC);

    descs.fs_count = htole32(3);
    descs.hs_count = htole32(3);
    descs.ms_os_count = htole32(1);

    // FS Interface
    descs.fs_intf.bLength = sizeof(descs.fs_intf);
    descs.fs_intf.bDescriptorType = USB_DT_INTERFACE;
    descs.fs_intf.bInterfaceNumber = 0;
    descs.fs_intf.bAlternateSetting = 0;
    descs.fs_intf.bNumEndpoints = 2;
    descs.fs_intf.bInterfaceClass = USB_CLASS_VENDOR_SPEC;
    descs.fs_intf.bInterfaceSubClass = 0xFF;
    descs.fs_intf.bInterfaceProtocol = 0xFF;
    descs.fs_intf.iInterface = 1;

    // FS EP Bulk IN
    descs.fs_source.bLength = sizeof(descs.fs_source);
    descs.fs_source.bDescriptorType = USB_DT_ENDPOINT;
    descs.fs_source.bEndpointAddress = USB_DIR_IN | 1;
    descs.fs_source.bmAttributes = USB_ENDPOINT_XFER_BULK;
    descs.fs_source.wMaxPacketSize = htole16(64);

    // FS EP Bulk OUT
    descs.fs_sink.bLength = sizeof(descs.fs_sink);
    descs.fs_sink.bDescriptorType = USB_DT_ENDPOINT;
    descs.fs_sink.bEndpointAddress = USB_DIR_OUT | 2;
    descs.fs_sink.bmAttributes = USB_ENDPOINT_XFER_BULK;
    descs.fs_sink.wMaxPacketSize = htole16(64);

    // HS Interface
    descs.hs_intf = descs.fs_intf;

    // HS EP Bulk IN
    descs.hs_source = descs.fs_source;
    descs.hs_source.wMaxPacketSize = htole16(512);

    // HS EP Bulk OUT
    descs.hs_sink = descs.fs_sink;
    descs.hs_sink.wMaxPacketSize = htole16(512);

    // MS OS Descriptors Header
    descs.os_header.interface = 0;
    descs.os_header.dwLength = htole32(sizeof(descs.os_header) + sizeof(descs.os_compat));
    descs.os_header.bcdVersion = htole16(0x0100);
    descs.os_header.wIndex = htole16(4); // Extended Compat ID
    descs.os_header.wCount = htole16(1);

    // MS OS Compatible ID
    descs.os_compat.bFirstInterfaceNumber = 4;
    descs.os_compat.Reserved1 = 1;
    std::memcpy(descs.os_compat.CompatibleID, "WINUSB\0\0", 8);
    std::memset(descs.os_compat.SubCompatibleID, 0, 8);
    std::memset(descs.os_compat.Reserved2, 0, 6);

    ssize_t ret = ::write(ep0_fd_, &descs, sizeof(descs));
    if (ret != sizeof(descs)) {
        std::cerr << "[FFSDevice] Failed to write V2 descriptors: " << strerror(errno)
                  << " (wrote " << ret << " expected " << sizeof(descs) << ")" << std::endl;
        return false;
    }

    FfsStrings strings{};
    strings.header.magic = htole32(FUNCTIONFS_STRINGS_MAGIC);
    strings.header.length = htole32(sizeof(strings));
    strings.header.str_count = htole32(1);
    strings.header.lang_count = htole32(1);
    strings.lang0.code = htole16(0x0409); // en-US
    std::memcpy(strings.lang0.str1, "USB Bulk Transport", sizeof("USB Bulk Transport"));

    ret = ::write(ep0_fd_, &strings, sizeof(strings));
    if (ret != sizeof(strings)) {
        std::cerr << "[FFSDevice] Failed to write strings: " << strerror(errno) << std::endl;
        return false;
    }

    std::cout << "[FFSDevice] FunctionFS descriptors and strings written successfully!" << std::endl;
    return true;
}

void FFSDevice::bind_udc() {
    std::string udc_name;
    for (int attempt = 0; attempt < 20; ++attempt) {
        std::ifstream udc_file("/sys/class/udc");
        if (udc_file >> udc_name && !udc_name.empty()) {
            break;
        }
        usleep(100000); // 100ms delay
    }

    if (!udc_name.empty()) {
        std::string udc_path = "/sys/kernel/config/usb_gadget/pi_composite/UDC";
        int fd = ::open(udc_path.c_str(), O_WRONLY);
        if (fd >= 0) {
            ssize_t res = ::write(fd, udc_name.c_str(), udc_name.size());
            ::close(fd);
            if (res == static_cast<ssize_t>(udc_name.size())) {
                std::cout << "[FFSDevice] Successfully bound UDC: " << udc_name << std::endl;
                return;
            } else {
                std::cerr << "[FFSDevice] write to UDC failed: " << strerror(errno) << std::endl;
            }
        } else {
            std::cerr << "[FFSDevice] Failed to open UDC node: " << strerror(errno) << std::endl;
        }
    } else {
        std::cerr << "[FFSDevice] Error: No UDC controller available in /sys/class/udc" << std::endl;
    }
}

void FFSDevice::ep0_event_loop() {
    struct usb_functionfs_event event;
    while (running_.load()) {
        ssize_t ret = ::read(ep0_fd_, &event, sizeof(event));
        if (ret < 0) {
            if (errno == EAGAIN || errno == EINTR) continue;
            if (!running_.load()) break;
            std::cerr << "[FFSDevice] Error reading ep0 events: " << strerror(errno) << std::endl;
            break;
        }

        switch (event.type) {
            case FUNCTIONFS_BIND:
                std::cout << "[FFSDevice Event] FUNCTIONFS_BIND" << std::endl;
                break;
            case FUNCTIONFS_UNBIND:
                std::cout << "[FFSDevice Event] FUNCTIONFS_UNBIND" << std::endl;
                break;
            case FUNCTIONFS_ENABLE:
                std::cout << "[FFSDevice Event] FUNCTIONFS_ENABLE" << std::endl;
                break;
            case FUNCTIONFS_DISABLE:
                std::cout << "[FFSDevice Event] FUNCTIONFS_DISABLE" << std::endl;
                break;
            case FUNCTIONFS_SETUP:
                break;
            default:
                break;
        }
    }
}

bool FFSDevice::send_packet(const void* payload, uint32_t length, uint64_t timestamp_us) {
    if (ep1_fd_ < 0) return false;

    PacketHeader header;
    header.magic = UBST_MAGIC;
    header.payload_length = length;
    header.timestamp_us = timestamp_us;

    struct iovec iov[2];
    iov[0].iov_base = &header;
    iov[0].iov_len = sizeof(header);
    iov[1].iov_base = const_cast<void*>(payload);
    iov[1].iov_len = length;

    int iov_count = (length > 0) ? 2 : 1;
    ssize_t total_expected = sizeof(header) + length;

    ssize_t ret = ::writev(ep1_fd_, iov, iov_count);
    if (ret != total_expected) {
        if (ret < 0 && (errno == EAGAIN || errno == EINTR)) {
            return false;
        }
        std::cerr << "[FFSDevice] writev failed: " << strerror(errno)
                  << " (wrote " << ret << " / " << total_expected << ")" << std::endl;
        return false;
    }
    return true;
}

bool FFSDevice::send_string(const std::string& text, uint64_t timestamp_us) {
    return send_packet(text.data(), static_cast<uint32_t>(text.size()), timestamp_us);
}

void FFSDevice::close() {
    running_.store(false);
    if (ep0_thread_.joinable()) {
        ep0_thread_.join();
    }
    if (ep1_fd_ >= 0) {
        ::close(ep1_fd_);
        ep1_fd_ = -1;
    }
    if (ep2_fd_ >= 0) {
        ::close(ep2_fd_);
        ep2_fd_ = -1;
    }
    if (ep0_fd_ >= 0) {
        ::close(ep0_fd_);
        ep0_fd_ = -1;
    }
}
