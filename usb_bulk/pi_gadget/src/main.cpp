#include <iostream>
#include <string>
#include <csignal>
#include <memory>
#include "camera/stream_source.hpp"
#include "usb/ffs_device.hpp"

static std::unique_ptr<FFSDevice> g_device;
static std::unique_ptr<StreamSource> g_source;

void signal_handler(int signal) {
    std::cout << "\n[Main] Caught signal " << signal << ", initiating clean shutdown..." << std::endl;
    if (g_source) g_source->stop();
    if (g_device) g_device->stop();
}

void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " --phase <1|2|3> [file_path]" << std::endl;
    std::cout << "  --phase 1            Continuous Hello World stream" << std::endl;
    std::cout << "  --phase 2 <file>     Stream file (e.g. test.h264)" << std::endl;
    std::cout << "  --phase 3            Stream live camera feed (rpicam-vid)" << std::endl;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    PhaseMode mode = PhaseMode::PHASE1_HELLO_WORLD;
    std::string file_path = "";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--phase" && i + 1 < argc) {
            int phase = std::stoi(argv[++i]);
            if (phase == 1) {
                mode = PhaseMode::PHASE1_HELLO_WORLD;
            } else if (phase == 2) {
                mode = PhaseMode::PHASE2_FILE_STREAM;
                if (i + 1 < argc && argv[i + 1][0] != '-') {
                    file_path = argv[++i];
                } else {
                    file_path = "/opt/usb-bulk-test/test.h264";
                }
            } else if (phase == 3) {
                mode = PhaseMode::PHASE3_RPICAM_VID;
            } else {
                std::cerr << "Invalid phase: " << phase << std::endl;
                return 1;
            }
        } else if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        }
    }

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    g_device = std::make_unique<FFSDevice>("/dev/ffs/usb-bulk");
    if (!g_device->init()) {
        std::cerr << "[Main] Failed to initialize FunctionFS device" << std::endl;
        return 1;
    }

    g_source = std::make_unique<StreamSource>(*g_device, mode, file_path);
    g_source->run();

    std::cout << "[Main] Cleaning up device resources..." << std::endl;
    g_device->close();
    std::cout << "[Main] Shutdown complete." << std::endl;
    return 0;
}
