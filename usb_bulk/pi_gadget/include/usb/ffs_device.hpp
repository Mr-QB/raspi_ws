#ifndef FFS_DEVICE_HPP
#define FFS_DEVICE_HPP

#include <string>
#include <vector>
#include <atomic>
#include <thread>
#include <cstdint>
#include <cstddef>
#include "ubst_protocol.h"

class FFSDevice {
public:
    FFSDevice(std::string ffs_path = "/dev/ffs/usb-bulk");
    ~FFSDevice();

    bool init();
    void close();

    // Sends a complete packet (header + payload) over Bulk IN
    bool send_packet(const void* payload, uint32_t length, uint64_t timestamp_us);

    // Helper to send a simple string
    bool send_string(const std::string& text, uint64_t timestamp_us);

    bool is_running() const { return running_.load(); }
    void stop() { running_.store(false); }

private:
    std::string ffs_path_;
    int ep0_fd_{-1};
    int ep1_fd_{-1}; // Bulk IN
    int ep2_fd_{-1}; // Bulk OUT

    std::atomic<bool> running_{false};
    std::atomic<bool> host_connected_{false};
    std::thread ep0_thread_;

    bool write_descriptors();
    void ep0_event_loop();
    void bind_udc();
    void unbind_udc();
};

#endif // FFS_DEVICE_HPP
