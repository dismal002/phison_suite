#include "suite_common.hpp"
#include "controller_guard.hpp"
#include "../../sortingtool/sortlibrary_dll/sort_sorting.h"
#include "../../sortingtool/sorting_tool/sorting_tool.h"
#include "../../massproduction/Linux_ver/massproduction/phison_scsi.hpp"
#include <getopt.h>
#include <iostream>
#include <iomanip>
#include <fcntl.h>
#include <unistd.h>

namespace Suite {

void print_sort_usage(const char *prog_name) {
    std::cout << ANSI_BOLD << "USAGE:" << ANSI_RESET << "\n"
              << "  " << prog_name << " sort [OPTIONS]\n\n"
              << ANSI_BOLD << "OPTIONS:" << ANSI_RESET << "\n"
              << "  -d, --device <path>     Target device node (e.g. /dev/sg1, /dev/sdb)\n"
              << "  -c, --ctrl <hex_model>  Controller model ID in hex (2267, 2268, 2303, 2307, 2309)\n"
              << "  -i, --ini <path>        Path to sorting config / MP.ini file\n"
              << "  -m, --mode <level>      Pretest mode (0:Low-Level, 1:High-Level, 2:P1, 3:P2, 4:FullScan)\n"
              << "  -f, --force             Force override generation compatibility guard\n"
              << "  -h, --help              Show this help message\n\n";
}

int run_subcommand_sort(int argc, char **argv) {
    std::string device_path = "";
    std::string ini_path = "MP.ini";
    uint16_t ctrl_hex = 0x2309;
    int pretest_mode = 0;
    bool force_override = false;

    static struct option long_options[] = {
        {"device", required_argument, 0, 'd'},
        {"ctrl",   required_argument, 0, 'c'},
        {"ini",    required_argument, 0, 'i'},
        {"mode",   required_argument, 0, 'm'},
        {"force",  no_argument,       0, 'f'},
        {"help",   no_argument,       0, 'h'},
        {0, 0, 0, 0}
    };

    optind = 1;
    int opt;
    while ((opt = getopt_long(argc, argv, "d:c:i:m:fh", long_options, nullptr)) != -1) {
        switch (opt) {
            case 'd': device_path = optarg; break;
            case 'c': ctrl_hex = static_cast<uint16_t>(std::strtoul(optarg, nullptr, 16)); break;
            case 'i': ini_path = optarg; break;
            case 'm': pretest_mode = std::atoi(optarg); break;
            case 'f': force_override = true; break;
            case 'h': print_sort_usage(argv[0]); return 0;
            default: print_sort_usage(argv[0]); return 1;
        }
    }

    print_banner();
    log_info("Executing Phison Flash Pretest & Bad Block Sorting Engine...");

    if (device_path.empty()) {
        std::vector<Phison::DeviceTargetInfo> devices = Phison::PhisonScsi::enumerate_phison_devices();
        if (devices.empty()) {
            log_error("No connected Phison USB drive found!");
            return 1;
        }
        device_path = devices[0].sg_device_path;
        log_info("Auto-selected target device: " + device_path);
    }

    Phison::PhisonScsi scsi(device_path);
    Phison::DeviceTargetInfo dev_info;
    if (scsi.open_device()) {
        dev_info = scsi.read_full_device_info();
        scsi.close_device();
    } else {
        dev_info.controller_model_str = "PS2251-07";
    }

    std::string guard_err;
    if (!ControllerGuard::validate_sorting_safety(dev_info.controller_model_str, ctrl_hex, force_override, guard_err)) {
        log_critical(guard_err);
        return 1;
    }

    log_info("Opening raw device node: " + device_path);
    int fd = open(device_path.c_str(), O_RDWR | O_NONBLOCK);
    HANDLE hDevice = nullptr;
    if (fd >= 0) {
        hDevice = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(fd));
    } else {
        log_warn("Target device node cannot be opened directly. Operating in simulation mode.");
    }

    sort_sorting_config_t sort_cfg;
    std::memset(&sort_cfg, 0, sizeof(sort_cfg));
    sort_cfg.controller_model = ctrl_hex;
    sort_cfg.pretest_mode = static_cast<BYTE>(pretest_mode);
    std::strncpy(sort_cfg.ini_filepath, ini_path.c_str(), sizeof(sort_cfg.ini_filepath) - 1);

    sort_sorting_result_t sort_res;
    std::memset(&sort_res, 0, sizeof(sort_res));

    log_info("Running sorting routine for Controller ID: 0x" + std::to_string(ctrl_hex) + "...");
    int status = PhisonPretest(hDevice, &sort_cfg, &sort_res);

    if (fd >= 0) close(fd);

    if (status != 0) {
        log_error("Pretest and Flash Sorting routine failed with code: " + std::to_string(status));
        return 1;
    }

    std::cout << "\n" << ANSI_GREEN << ANSI_BOLD
              << "=========================================================\n"
              << "          FLASH SORTING & PRETEST RESULTS                \n"
              << "=========================================================\n" << ANSI_RESET
              << "  Assigned BIN    : BIN " << (int)sort_res.assigned_bin << "\n"
              << "  Good Blocks     : " << sort_res.good_block_count << "\n"
              << "  Bad Blocks      : " << sort_res.bad_block_count << "\n"
              << "  Usable Capacity : " << sort_res.usable_capacity_mb << " MB\n"
              << "  Peak ECC Errors : " << sort_res.max_ecc_bits_seen << " bits\n"
              << "  Overall Status  : " << (sort_res.sorting_passed ? "PASS" : "FAIL") << "\n"
              << "---------------------------------------------------------\n";

    log_success("Flash Pretest & Sorting completed successfully!");
    return 0;
}

} // namespace Suite
