#include <linux/usb/functionfs.h>
#include <linux/usb/ch9.h>
#include <fcntl.h>
#include <unistd.h>
#include <endian.h>
#include <cstdint>
#include <iostream>
#include <cstring>
#include <cerrno>

struct __attribute__((packed)) DescsV2 {
    struct usb_functionfs_descs_head_v2 header;
    uint32_t fs_count;
    uint32_t hs_count;

    struct usb_interface_descriptor fs_intf;
    struct usb_endpoint_descriptor fs_in_ep;
    struct usb_endpoint_descriptor fs_out_ep;

    struct usb_interface_descriptor hs_intf;
    struct usb_endpoint_descriptor hs_in_ep;
    struct usb_endpoint_descriptor hs_out_ep;
};

int main() {
    int fd = open("/dev/ffs/usb-bulk/ep0", O_RDWR);
    if (fd < 0) {
        std::cerr << "Open ep0 failed: " << strerror(errno) << std::endl;
        return 1;
    }

    DescsV2 d{};
    d.header.magic = htole32(FUNCTIONFS_DESCRIPTORS_MAGIC_V2);
    d.header.length = htole32(sizeof(d));
    d.header.flags = htole32(FUNCTIONFS_HAS_FS_DESC | FUNCTIONFS_HAS_HS_DESC);
    d.fs_count = htole32(3);
    d.hs_count = htole32(3);

    // FS
    d.fs_intf.bLength = sizeof(d.fs_intf);
    d.fs_intf.bDescriptorType = USB_DT_INTERFACE;
    d.fs_intf.bInterfaceNumber = 0;
    d.fs_intf.bAlternateSetting = 0;
    d.fs_intf.bNumEndpoints = 2;
    d.fs_intf.bInterfaceClass = USB_CLASS_VENDOR_SPEC;
    d.fs_intf.bInterfaceSubClass = 0;
    d.fs_intf.bInterfaceProtocol = 0;
    d.fs_intf.iInterface = 1;

    d.fs_in_ep.bLength = sizeof(d.fs_in_ep);
    d.fs_in_ep.bDescriptorType = USB_DT_ENDPOINT;
    d.fs_in_ep.bEndpointAddress = USB_DIR_IN | 1;
    d.fs_in_ep.bmAttributes = USB_ENDPOINT_XFER_BULK;
    d.fs_in_ep.wMaxPacketSize = htole16(64);

    d.fs_out_ep.bLength = sizeof(d.fs_out_ep);
    d.fs_out_ep.bDescriptorType = USB_DT_ENDPOINT;
    d.fs_out_ep.bEndpointAddress = USB_DIR_OUT | 2;
    d.fs_out_ep.bmAttributes = USB_ENDPOINT_XFER_BULK;
    d.fs_out_ep.wMaxPacketSize = htole16(64);

    // HS
    d.hs_intf = d.fs_intf;
    d.hs_in_ep = d.fs_in_ep;
    d.hs_in_ep.wMaxPacketSize = htole16(512);

    d.hs_out_ep = d.fs_out_ep;
    d.hs_out_ep.wMaxPacketSize = htole16(512);

    ssize_t ret = write(fd, &d, sizeof(d));
    if (ret != sizeof(d)) {
        std::cerr << "Write descs V2 failed: " << strerror(errno) << " ret=" << ret << std::endl;
        close(fd);
        return 1;
    } else {
        std::cout << "Write descs V2 SUCCESS!" << std::endl;
    }

    struct {
        struct usb_functionfs_strings_head header;
        struct {
            uint16_t code;
            char str1[sizeof("USB Bulk Transport")];
        } __attribute__((packed)) lang0;
    } __attribute__((packed)) s{};

    s.header.magic = htole32(FUNCTIONFS_STRINGS_MAGIC);
    s.header.length = htole32(sizeof(s));
    s.header.str_count = htole32(1);
    s.header.lang_count = htole32(1);
    s.lang0.code = htole16(0x0409);
    std::memcpy(s.lang0.str1, "USB Bulk Transport", sizeof("USB Bulk Transport"));

    ret = write(fd, &s, sizeof(s));
    if (ret != sizeof(s)) {
        std::cerr << "Write strings failed: " << strerror(errno) << " ret=" << ret << std::endl;
        close(fd);
        return 1;
    } else {
        std::cout << "Write strings SUCCESS!" << std::endl;
    }

    close(fd);
    return 0;
}
