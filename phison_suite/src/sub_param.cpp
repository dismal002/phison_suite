#include "suite_common.hpp"
#include "controller_guard.hpp"
#include "../../massproduction/Linux_ver/massproduction/ini_parser.hpp"
#include "../../massproduction/Linux_ver/massproduction/param_config.hpp"
#include <getopt.h>
#include <iostream>
#include <fstream>

namespace Suite {

void print_param_usage(const char *prog_name) {
    std::cout << ANSI_BOLD << "USAGE:" << ANSI_RESET << "\n"
              << "  " << prog_name << " edit [OPTIONS]\n\n"
              << ANSI_BOLD << "OPTIONS:" << ANSI_RESET << "\n"
              << "  -i, --ini <path>     Path to MP.ini configuration file\n"
              << "  -c, --create <ic>    Create a fresh template INI for IC Type (e.g. PS2251-07, PS2251-67)\n"
              << "  -s, --set section.key=value  Set specific INI key parameter value\n"
              << "  -g, --get section.key        Get specific INI key parameter value\n"
              << "  -l, --list           List all sections and parameters in INI\n"
              << "  -v, --validate       Run strict validation checks against Phison parameter schema\n"
              << "  -h, --help           Show this help message\n\n";
}

int run_subcommand_param(int argc, char **argv) {
    std::string ini_path = "MP.ini";
    std::string create_ic = "";
    std::string set_kv = "";
    std::string get_k = "";
    bool list_all = false;
    bool validate_only = false;

    static struct option long_options[] = {
        {"ini",      required_argument, 0, 'i'},
        {"create",   required_argument, 0, 'c'},
        {"set",      required_argument, 0, 's'},
        {"get",      required_argument, 0, 'g'},
        {"list",     no_argument,       0, 'l'},
        {"validate", no_argument,       0, 'v'},
        {"help",     no_argument,       0, 'h'},
        {0, 0, 0, 0}
    };

    optind = 1;
    int opt;
    while ((opt = getopt_long(argc, argv, "i:c:s:g:lvh", long_options, nullptr)) != -1) {
        switch (opt) {
            case 'i': ini_path = optarg; break;
            case 'c': create_ic = optarg; break;
            case 's': set_kv = optarg; break;
            case 'g': get_k = optarg; break;
            case 'l': list_all = true; break;
            case 'v': validate_only = true; break;
            case 'h': print_param_usage(argv[0]); return 0;
            default: print_param_usage(argv[0]); return 1;
        }
    }

    print_banner();
    log_info("Executing Phison INI Parameter Configurator...");

    Phison::IniParser ini;

    if (!create_ic.empty()) {
        PhisonGeneration gen = ControllerGuard::get_generation(create_ic);
        log_info("Creating standard template INI file for IC [" + create_ic + "] (" + ControllerGuard::generation_to_string(gen) + ")...");
        
        ini.set_string("PenDriveMP", "IC Type", create_ic);
        ini.set_int("PenDriveMP", "FC1 FC2 Flag", 0xFF);
        
        if (gen == GEN_LEGACY_USB2) {
            ini.set_string("Firmware", "Burner File", "BN67V101.BIN");
            ini.set_string("Firmware", "Firmware Name", "FW67V101.BIN");
        } else {
            ini.set_string("Firmware", "Burner File", "BN07V106.BIN");
            ini.set_string("Firmware", "Firmware Name", "FW07V106.BIN");
        }

        ini.set_int("Configuration", "File System 1", 2);
        ini.set_string("Misc", "Volume Label", "PHISON_USB");
        ini.set_string("Customize Info", "USB VID", "0x13FE");
        ini.set_string("Customize Info", "USB PID", "0x4200");
        ini.set_string("Customize Info", "Vendor Name", "Phison");
        ini.set_string("Customize Info", "Product Name", "USB FLASH DRIVE");
        ini.set_string("Customize Info", "Serial Number", "000000000001");
        
        if (ini.save(ini_path)) {
            log_success("Saved new template INI to: " + ini_path);
            return 0;
        } else {
            log_error("Failed to write INI file: " + ini_path);
            return 1;
        }
    }

    if (!ini.load(ini_path)) {
        log_error("Could not load INI file: " + ini_path);
        return 1;
    }
    log_success("Loaded INI file: " + ini_path);

    std::string ic_type = ini.get_string("PenDriveMP", "IC Type", "PS2251-07");
    PhisonGeneration gen = ControllerGuard::get_generation(ic_type);
    std::cout << "  Configured IC Type : " << ANSI_YELLOW << ic_type << ANSI_RESET
              << " (" << ControllerGuard::generation_to_string(gen) << ")\n";

    if (!set_kv.empty()) {
        size_t dot_pos = set_kv.find('.');
        size_t eq_pos = set_kv.find('=');
        if (dot_pos == std::string::npos || eq_pos == std::string::npos || eq_pos <= dot_pos) {
            log_error("Invalid --set format. Expected section.key=value");
            return 1;
        }
        std::string sec = set_kv.substr(0, dot_pos);
        std::string key = set_kv.substr(dot_pos + 1, eq_pos - dot_pos - 1);
        std::string val = set_kv.substr(eq_pos + 1);

        ini.set_string(sec, key, val);
        if (ini.save(ini_path)) {
            log_success("Updated [" + sec + "] " + key + " = " + val + " in " + ini_path);
        } else {
            log_error("Failed to save updated INI to " + ini_path);
            return 1;
        }
    }

    if (!get_k.empty()) {
        size_t dot_pos = get_k.find('.');
        if (dot_pos == std::string::npos) {
            log_error("Invalid --get format. Expected section.key");
            return 1;
        }
        std::string sec = get_k.substr(0, dot_pos);
        std::string key = get_k.substr(dot_pos + 1);
        std::string val = ini.get_string(sec, key, "(NOT FOUND)");
        std::cout << ANSI_BOLD << "[" << sec << "] " << key << " = " << ANSI_GREEN << val << ANSI_RESET << "\n";
    }

    if (list_all || validate_only) {
        std::cout << "\n--- INI Configuration Contents (" << ini_path << ") ---\n";
        auto sections = ini.get_sections();
        for (const auto &s : sections) {
            std::cout << ANSI_CYAN << "[" << s << "]" << ANSI_RESET << "\n";
            const auto *entries = ini.get_section_entries(s);
            if (entries) {
                for (const auto &e : *entries) {
                    if (!e.is_comment_or_blank) {
                        std::cout << "  " << e.key << " = " << e.value << "\n";
                    }
                }
            }
        }
        std::cout << "--------------------------------------------------------\n";
    }

    Phison::ParamConfig validator;
    auto issues = validator.validate(ini);
    bool has_err = false;

    for (const auto &issue : issues) {
        if (issue.level == Phison::ValidationIssue::ERROR_LEVEL) {
            log_error("[" + issue.section + "] " + issue.key + ": " + issue.message);
            has_err = true;
        } else {
            log_warn("[" + issue.section + "] " + issue.key + ": " + issue.message);
        }
    }

    if (has_err) {
        log_error("INI Configuration validation failed with errors!");
        return 1;
    }

    log_success("INI Parameter Configuration verified successfully.");
    return 0;
}

} // namespace Suite
