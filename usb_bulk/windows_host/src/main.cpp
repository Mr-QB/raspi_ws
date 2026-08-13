#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <csignal>
#include <windows.h>
#include <bcrypt.h>

#include "usb/winusb_device.hpp"
#include "ubst_protocol.h"

#pragma comment(lib, "bcrypt.lib")

static WinUsbDevice* g_dev_ptr = nullptr;

BOOL WINAPI console_handler(DWORD signal) {
    if (signal == CTRL_C_EVENT || signal == CTRL_BREAK_EVENT || signal == CTRL_CLOSE_EVENT) {
        std::cout << "\n[Windows Host] Shutdown signal received." << std::endl;
        if (g_dev_ptr) g_dev_ptr->stop();
        return TRUE;
    }
    return FALSE;
}

std::string compute_sha256(const std::vector<uint8_t>& data) {
    BCRYPT_ALG_HANDLE h_alg = NULL;
    BCRYPT_HASH_HANDLE h_hash = NULL;
    BYTE hash[32] = { 0 };

    if (BCryptOpenAlgorithmProvider(&h_alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) != 0) return "";
    if (BCryptCreateHash(h_alg, &h_hash, NULL, 0, NULL, 0, 0) != 0) {
        BCryptCloseAlgorithmProvider(h_alg, 0);
        return "";
    }

    if (!data.empty()) {
        BCryptHashData(h_hash, const_cast<PUCHAR>(data.data()), static_cast<ULONG>(data.size()), 0);
    }

    BCryptFinishHash(h_hash, hash, sizeof(hash), 0);
    BCryptDestroyHash(h_hash);
    BCryptCloseAlgorithmProvider(h_alg, 0);

    std::stringstream ss;
    for (int i = 0; i < 32; ++i) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return ss.str();
}

void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [--phase1 | --phase2 [outfile] | --phase3 [outfile]]" << std::endl;
    std::cout << "  --phase1            Continuous Hello World receiver" << std::endl;
    std::cout << "  --phase2 [outfile]  Receive file stream, compute SHA256 & throughput" << std::endl;
    std::cout << "  --phase3 [outfile]  Receive video stream directly to H264 file for VLC/ffplay" << std::endl;
}

int main(int argc, char** argv) {
    SetConsoleCtrlHandler(console_handler, TRUE);

    int mode = 1;
    std::string out_filename = "stream.h264";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--phase1") {
            mode = 1;
        } else if (arg == "--phase2") {
            mode = 2;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                out_filename = argv[++i];
            }
        } else if (arg == "--phase3") {
            mode = 3;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                out_filename = argv[++i];
            }
        } else if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        }
    }

    WinUsbDevice device(0x1d6b, 0x0105);
    g_dev_ptr = &device;

    std::cout << "=======================================================" << std::endl;
    std::cout << "   USB Bulk Transport Windows Host Client (WinUSB)      " << std::endl;
    std::cout << "=======================================================" << std::endl;
    std::cout << "Selected Mode: Phase " << mode << std::endl;

    if (mode == 1) {
        std::cout << "Listening for continuous Hello World packets..." << std::endl;
        device.start_receive_loop([](const uint8_t* header_bytes, const uint8_t* payload, uint32_t payload_len, uint64_t timestamp_us) {
            std::string text(reinterpret_cast<const char*>(payload), payload_len);
            std::cout << text << std::endl;
        });
    } else if (mode == 2 || mode == 3) {
        std::ofstream outfile(out_filename, std::ios::binary);
        if (!outfile.is_open()) {
            std::cerr << "Error: Could not open output file " << out_filename << " for writing." << std::endl;
            return 1;
        }

        std::cout << "Receiving stream data to " << out_filename << "..." << std::endl;
        uint64_t total_bytes = 0;
        auto start_time = std::chrono::high_resolution_clock::now();
        std::vector<uint8_t> complete_file_buffer;

        device.start_receive_loop([&](const uint8_t* header_bytes, const uint8_t* payload, uint32_t payload_len, uint64_t timestamp_us) {
            if (payload_len > 0) {
                outfile.write(reinterpret_cast<const char*>(payload), payload_len);
                total_bytes += payload_len;

                if (mode == 2) {
                    complete_file_buffer.insert(complete_file_buffer.end(), payload, payload + payload_len);
                }

                auto now = std::chrono::high_resolution_clock::now();
                double elapsed_sec = std::chrono::duration<double>(now - start_time).count();
                if (elapsed_sec > 0.0) {
                    double mb = static_cast<double>(total_bytes) / (1024.0 * 1024.0);
                    double mbps = mb / elapsed_sec;
                    std::cout << "\rReceived: " << std::fixed << std::setprecision(2) << mb << " MB ("
                              << mbps << " MB/s)" << std::flush;
                }
            }
        });

        outfile.close();
        std::cout << "\nStream complete. Total Received: " << total_bytes << " bytes." << std::endl;

        if (mode == 2 && !complete_file_buffer.empty()) {
            std::cout << "Calculating SHA256 checksum..." << std::endl;
            std::string sha256_hex = compute_sha256(complete_file_buffer);
            std::cout << "Received File SHA256: " << sha256_hex << std::endl;
        }
    }

    g_dev_ptr = nullptr;
    std::cout << "Host application exiting cleanly." << std::endl;
    return 0;
}
