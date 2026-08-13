#include "camera/stream_source.hpp"
#include <iostream>
#include <fstream>
#include <thread>
#include <cstdio>
#include <cstring>
#include <unistd.h>

StreamSource::StreamSource(FFSDevice& device, PhaseMode mode, std::string file_path)
    : device_(device), mode_(mode), file_path_(std::move(file_path)) {}

StreamSource::~StreamSource() {
    stop();
}

void StreamSource::stop() {
    running_.store(false);
}

void StreamSource::run() {
    running_.store(true);
    switch (mode_) {
        case PhaseMode::PHASE1_HELLO_WORLD:
            run_phase1();
            break;
        case PhaseMode::PHASE2_FILE_STREAM:
            run_phase2();
            break;
        case PhaseMode::PHASE3_RPICAM_VID:
            run_phase3();
            break;
    }
}

void StreamSource::run_phase1() {
    std::cout << "[StreamSource] Starting Phase 1: Continuous Hello World transmission..." << std::endl;
    const std::string msg = "Hello World";
    uint64_t count = 0;

    while (running_.load() && device_.is_running()) {
        uint64_t ts = get_timestamp_us();
        if (device_.send_string(msg, ts)) {
            count++;
            if (count % 1000 == 0) {
                std::cout << "[StreamSource] Sent " << count << " Hello World packets" << std::endl;
            }
        } else {
            // Throttling / wait on disconnect
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    std::cout << "[StreamSource] Phase 1 stopped." << std::endl;
}

void StreamSource::run_phase2() {
    std::cout << "[StreamSource] Starting Phase 2: File streaming from " << file_path_ << "..." << std::endl;
    std::ifstream file(file_path_, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "[StreamSource] Error: Cannot open file " << file_path_ << std::endl;
        return;
    }

    std::vector<uint8_t> buffer(UBST_MAX_PAYLOAD_SIZE);
    uint64_t total_bytes = 0;

    while (running_.load() && device_.is_running() && file.good()) {
        file.read(reinterpret_cast<char*>(buffer.data()), buffer.size());
        std::streamsize bytes_read = file.gcount();
        if (bytes_read <= 0) break;

        uint64_t ts = get_timestamp_us();
        while (running_.load() && device_.is_running()) {
            if (device_.send_packet(buffer.data(), static_cast<uint32_t>(bytes_read), ts)) {
                total_bytes += bytes_read;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    std::cout << "[StreamSource] Phase 2 finished. Sent " << total_bytes << " bytes." << std::endl;
}

void StreamSource::run_phase3() {
    std::cout << "[StreamSource] Starting Phase 3: Live camera stream via rpicam-vid..." << std::endl;
    const char* cmd = "rpicam-vid --codec h264 --inline -o -";
    FILE* pipe = popen(cmd, "r");
    if (!pipe) {
        std::cerr << "[StreamSource] Error: Failed to launch rpicam-vid command pipe" << std::endl;
        return;
    }

    std::vector<uint8_t> buffer(UBST_MAX_PAYLOAD_SIZE);
    uint64_t total_bytes = 0;

    while (running_.load() && device_.is_running()) {
        size_t n = fread(buffer.data(), 1, buffer.size(), pipe);
        if (n == 0) {
            if (feof(pipe) || ferror(pipe)) break;
            continue;
        }

        uint64_t ts = get_timestamp_us();
        while (running_.load() && device_.is_running()) {
            if (device_.send_packet(buffer.data(), static_cast<uint32_t>(n), ts)) {
                total_bytes += n;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    pclose(pipe);
    std::cout << "[StreamSource] Phase 3 stopped. Sent " << total_bytes << " video stream bytes." << std::endl;
}
