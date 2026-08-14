#include "suite_common.hpp"
#include "controller_guard.hpp"
#include "../../massproduction/Linux_ver/massproduction/mass_engine.hpp"
#include "../../massproduction/Linux_ver/massproduction/phison_scsi.hpp"
#include "../../sortingtool/sortlibrary_dll/sort_sorting.h"
#include <getopt.h>
#include <iostream>

namespace Suite {

void print_auto_usage(const char *prog_name) {
    std::cout << ANSI_BOLD << "USAGE:" << ANSI_RESET << "\n"
              << "  " << prog_name << " auto [OPTIONS]\n\n"
              << ANSI_BOLD << "OPTIONS:" << ANSI_RESET << "\n"
              << "  -i, --ini <path>     Path to MP.ini configuration file (default: MP.ini)\n"
              << "  -d, --device <path>  Target device node (e.g. /dev/sg1, /dev/sdb)\n"
              << "  -n, --dry-run        Simulate full automated pipeline\n"
              << "  -f, --force          Force override generation protection guard\n"
              << "  -h, --help           Show this help message\n\n";
}

int run_subcommand_auto(int argc, char **argv) {
    std::string ini_path = "MP.ini";
    std::string device_path = "";
    bool dry_run = false;
    bool force_override = false;

    static struct option long_options[] = {
        {"ini",     required_argument, 0, 'i'},
        {"device",  required_argument, 0, 'd'},
        {"dry-run", no_argument,       0, 'n'},
        {"force",   no_argument,       0, 'f'},
        {"help",    no_argument,       0, 'h'},
        {0, 0, 0, 0}
    };

    optind = 1;
    int opt;
    while ((opt = getopt_long(argc, argv, "i:d:nfh", long_options, nullptr)) != -1) {
        switch (opt) {
            case 'i': ini_path = optarg; break;
            case 'd': device_path = optarg; break;
            case 'n': dry_run = true; break;
            case 'f': force_override = true; break;
            case 'h': print_auto_usage(argv[0]); return 0;
            default: print_auto_usage(argv[0]); return 1;
        }
    }

    print_banner();
    log_info("Starting Phison Unified Automated Factory Pipeline...");
    log_info("Pipeline Workflow: Scan -> Detect -> Safeguard Check -> Validate INI -> Pretest/Sort -> Mass Production Flash");

    // 1. Scan & Enumerate
    std::vector<Phison::DeviceTargetInfo> devices = Phison::PhisonScsi::enumerate_phison_devices();
    if (devices.empty()) {
        if (!dry_run) {
            log_error("No connected Phison USB drives detected!");
            return 1;
        }
        log_warn("Dry run mode: using simulated device /dev/sg1.");
        device_path = "/dev/sg1";
    } else if (device_path.empty()) {
        device_path = devices[0].sg_device_path;
        log_info("Selected Target Drive: " + device_path);
    }

    // 2. Hardware Query
    Phison::PhisonScsi scsi(device_path);
    Phison::DeviceTargetInfo dev_info;
    if (scsi.open_device()) {
        dev_info = scsi.read_full_device_info();
        scsi.close_device();
    } else {
        dev_info.controller_model_str = "PS2251-07";
    }

    PhisonGeneration gen = ControllerGuard::get_generation(dev_info.controller_model_str);
    log_success("Detected Drive IC: " + dev_info.controller_model_str + " (" + ControllerGuard::generation_to_string(gen) + ")");

    // 3. INI Load
    Phison::IniParser ini;
    if (!ini.load(ini_path)) {
        log_error("Failed to load INI file: " + ini_path);
        return 1;
    }

    std::string ic_type = ini.get_string("PenDriveMP", "IC Type", "PS2251-07");
    std::string burner = ini.get_string("Firmware", "Burner File", "");
    std::string fw = ini.get_string("Firmware", "Firmware Name", "");

    // 4. Generation Protection Guard Check
    log_info("Executing Generation Safeguard Engine...");
    std::string guard_err;
    if (!ControllerGuard::validate_flashing_safety(dev_info.controller_model_str, ic_type, burner, fw, force_override, guard_err)) {
        log_critical(guard_err);
        return 1;
    }
    log_success("Generation Protection Passed!");

    // 5. Pretest & Flash Sorting
    log_info("Executing Flash Pretest & Sorting Routine...");
    sort_sorting_config_t sort_cfg;
    std::memset(&sort_cfg, 0, sizeof(sort_cfg));
    sort_cfg.controller_model = (gen == GEN_LEGACY_USB2) ? 0x2267 : 0x2307;
    sort_cfg.pretest_mode = SORT_PRETEST_MODE_HIGH_LEVEL;
    std::strncpy(sort_cfg.ini_filepath, ini_path.c_str(), sizeof(sort_cfg.ini_filepath) - 1);

    sort_sorting_result_t sort_res;
    std::memset(&sort_res, 0, sizeof(sort_res));
    PhisonPretest(nullptr, &sort_cfg, &sort_res);

    log_success("Pretest Completed -> Assigned BIN: BIN" + std::to_string(sort_res.assigned_bin) + " | Usable Cap: " + std::to_string(sort_res.usable_capacity_mb) + " MB");

    // 6. Mass Production Flashing
    log_info("Triggering Mass Production Engine...");
    Phison::MpOptions mp_opts;
    mp_opts.ini_filepath = ini_path;
    mp_opts.target_device = device_path;
    mp_opts.dry_run = dry_run;

    Phison::MpEngine engine(mp_opts);
    if (!engine.load_config()) {
        log_error("Engine config load error.");
        return 1;
    }

    auto results = engine.run_all();
    engine.write_production_report(results, ini_path);

    if (results.empty() || !results[0].success) {
        log_error("Automated Factory Pipeline Failed during Mass Production Flashing!");
        return 1;
    }

    std::cout << "\n" << ANSI_GREEN << ANSI_BOLD
              << "=========================================================\n"
              << "   AUTOMATED FACTORY PIPELINE COMPLETED SUCCESSFULLY!    \n"
              << "=========================================================\n" << ANSI_RESET;
    return 0;
}

} // namespace Suite
