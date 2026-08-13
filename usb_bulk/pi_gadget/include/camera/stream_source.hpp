#ifndef STREAM_SOURCE_HPP
#define STREAM_SOURCE_HPP

#include <string>
#include <vector>
#include <cstdint>
#include <chrono>
#include "usb/ffs_device.hpp"

enum class PhaseMode {
    PHASE1_HELLO_WORLD,
    PHASE2_FILE_STREAM,
    PHASE3_RPICAM_VID
};

class StreamSource {
public:
    StreamSource(FFSDevice& device, PhaseMode mode, std::string file_path = "");
    ~StreamSource();

    void run();
    void stop();

private:
    FFSDevice& device_;
    PhaseMode mode_;
    std::string file_path_;
    std::atomic<bool> running_{false};

    void run_phase1();
    void run_phase2();
    void run_phase3();

    static uint64_t get_timestamp_us() {
        auto now = std::chrono::steady_clock::now().time_since_epoch();
        return std::chrono::duration_cast<std::chrono::microseconds>(now).count();
    }
};

#endif // STREAM_SOURCE_HPP
