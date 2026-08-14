#include "ini_parser.hpp"
#include "param_config.hpp"
#include "phison_scsi.hpp"
#include "mass_engine.hpp"
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>

using namespace Phison;

static void print_banner() {
    std::cout << "\033[1;36m"
              << "╔════════════════════════════════════════════════════════════╗\n"
              << "║    Phison Mass Production — Flashing Engine v3.70          ║\n"
              << "║    Native Linux ANSI/ISO C++ Command Line Application      ║\n"
              << "╚════════════════════════════════════════════════════════════╝\n"
              << "\033[0m";
}

static void print_help(const char* prog_name) {
    print_banner();
    std::cout << "Usage:\n"
              << "  " << prog_name << " --ini <config.ini> [options]\n\n"
              << "Options:\n"
              << "  -i, --ini <path>     Path to Mass Production configuration INI file (required for MP)\n"
              << "  -d, --dev <path>     Target specific SCSI generic device (e.g., /dev/sg1)\n"
              << "  -a, --all            Scan and program all connected Phison USB drives\n"
              << "  -n, --dry-run        Simulate production run without writing to physical drives\n"
              << "  -s, --serial <sn>    Override initial production serial number\n"
              << "  -f, --fw-dir <dir>   Directory containing BN*.BIN and FW*.BIN firmware files\n"
              << "  -l, --list           List all detected Phison devices and current mode\n"
              << "  -b, --batch          Non-interactive factory automation mode\n"
              << "  -h, --help           Show this help menu\n\n"
              << "Examples:\n"
              << "  " << prog_name << " --list\n"
              << "  " << prog_name << " --ini MP_PS2251-07.ini --dry-run\n"
              << "  " << prog_name << " --ini MP_PS2251-07.ini --dev /dev/sg1\n"
              << "  " << prog_name << " --ini MP_PS2251-07.ini --all --batch\n\n";
}

static void list_connected_devices() {
    print_banner();
    std::cout << "\033[1;33m[*] Scanning for connected Phison USB drives...\033[0m\n\n";

    std::vector<DeviceTargetInfo> devices = PhisonScsi::enumerate_phison_devices();
    if (devices.empty()) {
        std::cout << "  \033[1;31mNo Phison USB devices detected in /dev/sg*.\033[0m\n";
        std::cout << "  (Ensure drives are plugged in and you have root / sg privileges)\n\n";
        return;
    }

    std::cout << std::left << std::setw(12) << "Device"
              << std::setw(16) << "Controller"
              << std::setw(14) << "VID:PID"
              << std::setw(22) << "Drive Mode"
              << std::setw(16) << "Capacity"
              << "Firmware\n";
    std::cout << std::string(85, '-') << "\n";

    for (const auto& dev : devices) {
        char vid_pid[16];
        std::snprintf(vid_pid, sizeof(vid_pid), "%04X:%04X", dev.vid, dev.pid);

        double cap_gb = static_cast<double>(dev.total_capacity_bytes) / (1024.0 * 1024.0 * 1024.0);
        char cap_str[16];
        if (dev.total_capacity_bytes > 0) {
            std::snprintf(cap_str, sizeof(cap_str), "%.2f GB", cap_gb);
        } else {
            std::snprintf(cap_str, sizeof(cap_str), "N/A");
        }

        std::cout << "\033[1;32m" << std::left << std::setw(12) << dev.sg_device_path << "\033[0m"
                  << std::setw(16) << dev.controller_model_str
                  << std::setw(14) << vid_pid
                  << std::setw(22) << dev.mode_str
                  << std::setw(16) << cap_str
                  << (dev.fw_version.empty() ? "N/A" : dev.fw_version) << "\n";
    }
    std::cout << "\n";
}

int main(int argc, char* argv[]) {
    MpOptions options;
    options.dry_run = false;
    options.batch_mode = false;
    options.auto_increment_sn = true;

    bool list_mode = false;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            print_help(argv[0]);
            return 0;
        } else if (arg == "-l" || arg == "--list") {
            list_mode = true;
        } else if ((arg == "-i" || arg == "--ini") && i + 1 < argc) {
            options.ini_filepath = argv[++i];
        } else if ((arg == "-d" || arg == "--dev") && i + 1 < argc) {
            options.target_device = argv[++i];
        } else if (arg == "-a" || arg == "--all") {
            options.target_device = "";
        } else if (arg == "-n" || arg == "--dry-run") {
            options.dry_run = true;
        } else if ((arg == "-s" || arg == "--serial") && i + 1 < argc) {
            options.override_serial = argv[++i];
        } else if ((arg == "-f" || arg == "--fw-dir") && i + 1 < argc) {
            options.fw_dir = argv[++i];
        } else if (arg == "-b" || arg == "--batch") {
            options.batch_mode = true;
        }
    }

    if (list_mode) {
        list_connected_devices();
        return 0;
    }

    if (options.ini_filepath.empty()) {
        print_help(argv[0]);
        std::cout << "\033[1;31m[!] Error: No INI file specified. Pass --ini <config.ini>\033[0m\n";
        return 1;
    }

    print_banner();

    MpEngine engine(options);
    if (!engine.load_config()) {
        std::cerr << "\033[1;31m[!] Failed to load INI configuration file: " << options.ini_filepath << "\033[0m\n";
        return 1;
    }

    std::cout << "\033[1;34m[*] Loaded INI Configuration: " << options.ini_filepath << "\033[0m\n";
    if (options.dry_run) {
        std::cout << "\033[1;33m[*] DRY RUN MODE ACTIVE — No physical drive writes will be performed.\033[0m\n";
    }

    std::vector<DeviceMpResult> results = engine.run_all();

    if (results.empty()) {
        std::cout << "\033[1;31m[!] No matching Phison devices found for processing.\033[0m\n";
        return 1;
    }

    std::cout << "\n\033[1;36m=================== MASS PRODUCTION RESULTS SUMMARY ===================\033[0m\n";
    bool all_pass = true;
    for (size_t i = 0; i < results.size(); i++) {
        const auto& res = results[i];
        if (!res.success) all_pass = false;

        std::cout << "Port #" << (i + 1) << " [" << res.device_path << "]: ";
        if (res.success) {
            std::cout << "\033[1;32m[PASS]\033[0m Serial: " << res.serial_number
                      << " (" << res.controller_model << ") - " << res.duration_seconds << "s\n";
        } else {
            std::cout << "\033[1;31m[FAIL]\033[0m Error: " << res.status_msg << "\n";
        }

        for (const auto& log : res.step_logs) {
            std::cout << "  " << log << "\n";
        }
        std::cout << "-----------------------------------------------------------------------\n";
    }

    MpEngine::write_production_report(results, options.ini_filepath);
    std::cout << "\033[1;32m[+] Production log report written to ./Reports/\033[0m\n\n";

    return all_pass ? 0 : 2;
}
