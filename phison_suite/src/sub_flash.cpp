#include "suite_common.hpp"
#include "controller_guard.hpp"
#include "../../massproduction/Linux_ver/massproduction/mass_engine.hpp"
#include "../../massproduction/Linux_ver/massproduction/phison_scsi.hpp"
#include <getopt.h>
#include <iostream>

namespace Suite {

void print_flash_usage(const char *prog_name) {
    std::cout << ANSI_BOLD << "USAGE:" << ANSI_RESET << "\n"
              << "  " << prog_name << " flash [OPTIONS]\n\n"
              << ANSI_BOLD << "OPTIONS:" << ANSI_RESET << "\n"
              << "  -i, --ini <path>     Path to MP.ini configuration file (default: MP.ini)\n"
              << "  -d, --device <path>  Target device node (e.g. /dev/sg1, /dev/sdb)\n"
              << "  -n, --dry-run        Simulate full flashing pipeline without writing to flash\n"
              << "  -f, --force          Force override generation safety guard\n"
              << "  -h, --help           Show this help message\n\n";
}

int run_subcommand_flash(int argc, char **argv) {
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
            case 'h': print_flash_usage(argv[0]); return 0;
            default: print_flash_usage(argv[0]); return 1;
        }
    }

    print_banner();
    log_info("Executing Phison Mass Production Low-Level Flasher...");

    Phison::IniParser ini;
    if (!ini.load(ini_path)) {
        log_error("Failed to load INI configuration: " + ini_path);
        return 1;
    }

    if (device_path.empty()) {
        std::vector<Phison::DeviceTargetInfo> devices = Phison::PhisonScsi::enumerate_phison_devices();
        if (devices.empty()) {
            if (!dry_run) {
                log_error("No connected Phison storage device found!");
                return 1;
            }
            device_path = "/dev/sg1";
        } else {
            device_path = devices[0].sg_device_path;
        }
        log_info("Target device: " + device_path);
    }

    Phison::PhisonScsi scsi(device_path);
    Phison::DeviceTargetInfo dev_info;
    if (scsi.open_device()) {
        dev_info = scsi.read_full_device_info();
        scsi.close_device();
    } else {
        dev_info.controller_model_str = ini.get_string("PenDriveMP", "IC Type", "PS2251-07");
    }

    std::string ic_type = ini.get_string("PenDriveMP", "IC Type", "PS2251-07");
    std::string burner = ini.get_string("Firmware", "Burner File", "");
    std::string fw = ini.get_string("Firmware", "Firmware Name", "");

    log_info("Running Generation Compatibility Safeguard Engine...");
    std::string guard_err;
    if (!ControllerGuard::validate_flashing_safety(dev_info.controller_model_str, ic_type, burner, fw, force_override, guard_err)) {
        log_critical(guard_err);
        return 1;
    }
    log_success("Generation protection verified! Drive and Firmware are compatible.");

    Phison::MpOptions mp_opts;
    mp_opts.ini_filepath = ini_path;
    mp_opts.target_device = device_path;
    mp_opts.dry_run = dry_run;

    Phison::MpEngine engine(mp_opts);
    if (!engine.load_config()) {
        log_error("Failed to load engine config.");
        return 1;
    }

    log_info("Starting Mass Production Flashing Process" + std::string(dry_run ? " [DRY RUN]" : "") + "...");
    auto results = engine.run_all();
    engine.write_production_report(results, ini_path);

    if (results.empty() || !results[0].success) {
        log_error("Mass production flashing failed!");
        return 1;
    }

    log_success("Mass Production Flashing Completed Successfully!");
    return 0;
}

} // namespace Suite
