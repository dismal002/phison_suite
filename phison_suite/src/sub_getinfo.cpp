#include "suite_common.hpp"
#include "controller_guard.hpp"
#include "../../massproduction/Linux_ver/massproduction/phison_scsi.hpp"
#include <getopt.h>
#include <iostream>
#include <iomanip>

namespace Suite {

void print_getinfo_usage(const char *prog_name) {
    std::cout << ANSI_BOLD << "USAGE:" << ANSI_RESET << "\n"
              << "  " << prog_name << " getinfo [OPTIONS]\n\n"
              << ANSI_BOLD << "OPTIONS:" << ANSI_RESET << "\n"
              << "  -d, --device <path>  Target device node (e.g. /dev/sg1, /dev/sdb)\n"
              << "  -s, --scan           Scan and display all connected Phison drives\n"
              << "  -v, --verbose        Show raw hex SCSI buffers and extended metadata\n"
              << "  -h, --help           Show this help message\n\n";
}

int run_subcommand_getinfo(int argc, char **argv) {
    std::string device_path = "";
    bool scan_only = false;
    bool verbose = false;

    static struct option long_options[] = {
        {"device",  required_argument, 0, 'd'},
        {"scan",    no_argument,       0, 's'},
        {"verbose", no_argument,       0, 'v'},
        {"help",    no_argument,       0, 'h'},
        {0, 0, 0, 0}
    };

    optind = 1;
    int opt;
    while ((opt = getopt_long(argc, argv, "d:svh", long_options, nullptr)) != -1) {
        switch (opt) {
            case 'd': device_path = optarg; break;
            case 's': scan_only = true; break;
            case 'v': verbose = true; break;
            case 'h': print_getinfo_usage(argv[0]); return 0;
            default: print_getinfo_usage(argv[0]); return 1;
        }
    }

    print_banner();
    log_info("Executing Drive Diagnostic & Hardware Identification Module...");

    std::vector<Phison::DeviceTargetInfo> devices = Phison::PhisonScsi::enumerate_phison_devices();

    if (scan_only || device_path.empty()) {
        std::cout << ANSI_GREEN << "\n[+] Found " << devices.size() << " connected Phison storage device(s):\n" << ANSI_RESET;
        if (devices.empty()) {
            std::cout << "  (No Phison drives detected. Connect a Phison USB drive or specify --device /dev/sgX)\n\n";
            return 0;
        }

        for (size_t i = 0; i < devices.size(); ++i) {
            const auto &dev = devices[i];
            PhisonGeneration gen = ControllerGuard::get_generation(dev.controller_model_str);
            std::cout << "  [" << (i + 1) << "] Node: " << ANSI_BOLD << dev.sg_device_path << ANSI_RESET
                      << " (Block: " << dev.block_device_path << ")\n"
                      << "      Vendor/Product: " << dev.vendor_string << " " << dev.product_string << "\n"
                      << "      Controller    : " << ANSI_YELLOW << dev.controller_model_str << ANSI_RESET 
                      << " (" << ControllerGuard::generation_to_string(gen) << ")\n"
                      << "      Mode          : " << dev.mode_str << "\n"
                      << "      Capacity      : " << (dev.total_capacity_bytes / (1024 * 1024)) << " MB\n\n";
        }
        if (scan_only) return 0;
        device_path = devices[0].sg_device_path;
        log_info("Auto-selected target device: " + device_path);
    }

    log_info("Opening connection to " + device_path + "...");
    Phison::PhisonScsi scsi(device_path);
    if (!scsi.open_device()) {
        log_error("Failed to open SCSI device: " + device_path);
        return 1;
    }

    Phison::DeviceTargetInfo dev_info = scsi.read_full_device_info();
    PhisonGeneration gen = ControllerGuard::get_generation(dev_info.controller_model_str);

    std::cout << "\n" << ANSI_CYAN << ANSI_BOLD
              << "=========================================================\n"
              << "          PHISON DEVICE DIAGNOSTIC METADATA              \n"
              << "=========================================================\n" << ANSI_RESET
              << "  Target Node    : " << dev_info.sg_device_path << " (" << dev_info.block_device_path << ")\n"
              << "  Vendor String  : " << dev_info.vendor_string << "\n"
              << "  Product String : " << dev_info.product_string << "\n"
              << "  Firmware Rev   : " << dev_info.rev_string << "\n"
              << "  Serial Number  : " << (dev_info.serial_number.empty() ? "N/A" : dev_info.serial_number) << "\n"
              << "  Controller IC  : " << ANSI_YELLOW << ANSI_BOLD << dev_info.controller_model_str << ANSI_RESET << "\n"
              << "  Generation     : " << ANSI_GREEN << ControllerGuard::generation_to_string(gen) << ANSI_RESET << "\n"
              << "  Drive Mode     : " << dev_info.mode_str << "\n"
              << "  Total Capacity : " << (dev_info.total_capacity_bytes / (1024 * 1024)) << " MB (" << dev_info.total_capacity_bytes << " bytes)\n"
              << "---------------------------------------------------------\n";

    if (verbose) {
        log_info("Querying Vendor Information Pages (0xFE / 0xFF21 / 0x06)...");
        uint8_t vendor_buf[512];
        if (scsi.query_vendor_info_ff21(vendor_buf)) {
            std::cout << "  [+] FF21 Vendor Page Query: Successful (512 bytes read)\n";
        }
        if (scsi.query_vendor_info_06(vendor_buf)) {
            std::cout << "  [+] 06 Vendor Page Query  : Successful (512 bytes read)\n";
        }
    }

    log_success("Drive diagnostic completed successfully.");
    return 0;
}

} // namespace Suite
