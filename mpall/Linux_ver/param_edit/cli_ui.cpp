#include "cli_ui.hpp"
#include <iostream>
#include <iomanip>
#include <limits>
#include <sstream>

namespace Phison {

// ANSI escape codes
static const std::string RESET   = "\033[0m";
static const std::string BOLD    = "\033[1m";
static const std::string RED     = "\033[31m";
static const std::string GREEN   = "\033[32m";
static const std::string YELLOW  = "\033[33m";
static const std::string BLUE    = "\033[34m";
static const std::string CYAN    = "\033[36m";
static const std::string MAGENTA = "\033[35m";

std::string CliUI::colorize(const std::string& text, const std::string& color_code) {
    return color_code + text + RESET;
}

void CliUI::print_banner() {
    std::cout << colorize("================================================================", CYAN) << "\n";
    std::cout << colorize("   Phison Parameter Editor CLI for Linux (MPTool / UPTool)", BOLD + GREEN) << "\n";
    std::cout << colorize("   Factory Parameter Tool - Ported from Param_Edit.exe", CYAN) << "\n";
    std::cout << colorize("================================================================", CYAN) << "\n\n";
}

void CliUI::print_help(const std::string& prog_name) {
    print_banner();
    std::cout << colorize("Usage: ", BOLD) << prog_name << " <command> [options]\n\n";
    std::cout << colorize("Commands:\n", BOLD + YELLOW);
    std::cout << "  --show, -s <file.ini>             Display parameter INI contents\n";
    std::cout << "  --create, -c <file.ini>           Create a new parameter INI file\n";
    std::cout << "  --preset, -p <file.ini>           Generate preset params (--ic <ic> --mode <mode>)\n";
    std::cout << "  --get, -g <file.ini> <sec> <key>  Get a parameter value\n";
    std::cout << "  --set, -e <file.ini> <sec> <key> <val>  Set a parameter value\n";
    std::cout << "  --validate, -v <file.ini>         Validate parameter INI file\n";
    std::cout << "  --interactive, -i <file.ini>      Launch interactive terminal menu\n";
    std::cout << "  --json <file.ini>                 Export parameter INI as JSON\n";
    std::cout << "  --help, -h                        Display this help message\n\n";

    std::cout << colorize("Options:\n", BOLD + YELLOW);
    std::cout << "  --ic <model>                      Specify IC Controller (e.g., PS2251-07)\n";
    std::cout << "  --mode <num>                      Specify Partition Mode (e.g., 3, 7, 8, 21)\n";
    std::cout << "  --vid <hex4>                      Specify USB Vendor ID (e.g., 13FE)\n";
    std::cout << "  --pid <hex4>                      Specify USB Product ID (e.g., 3E00)\n\n";

    std::cout << colorize("Examples:\n", BOLD + YELLOW);
    std::cout << "  " << prog_name << " --create MP.ini --ic PS2251-07 --mode 21\n";
    std::cout << "  " << prog_name << " --show MP.ini\n";
    std::cout << "  " << prog_name << " --set MP.ini \"Customize Info\" \"USB VID\" \"13FE\"\n";
    std::cout << "  " << prog_name << " --validate MP.ini\n";
    std::cout << "  " << prog_name << " --interactive MP.ini\n";
}

void CliUI::display_params(const IniParser& parser, bool use_json) {
    auto sections = parser.get_section_names();
    if (use_json) {
        std::cout << "{\n";
        for (size_t i = 0; i < sections.size(); ++i) {
            const std::string& sec = sections[i];
            std::cout << "  \"" << sec << "\": {\n";
            auto entries = parser.get_section_entries(sec);
            for (size_t j = 0; j < entries.size(); ++j) {
                std::cout << "    \"" << entries[j].first << "\": \"" << entries[j].second << "\"";
                if (j + 1 < entries.size()) std::cout << ",";
                std::cout << "\n";
            }
            std::cout << "  }";
            if (i + 1 < sections.size()) std::cout << ",";
            std::cout << "\n";
        }
        std::cout << "}\n";
        return;
    }

    print_banner();
    for (const auto& sec : sections) {
        std::cout << colorize("[" + sec + "]", BOLD + BLUE) << "\n";
        auto entries = parser.get_section_entries(sec);
        for (const auto& kv : entries) {
            std::cout << "  " << std::left << std::setw(28) << colorize(kv.first, CYAN)
                      << " = " << colorize(kv.second, BOLD) << "\n";
        }
        std::cout << "\n";
    }
}

bool CliUI::print_validation_report(const std::vector<ValidationIssue>& issues) {
    print_banner();
    std::cout << colorize("=== Parameter File Validation Report ===", BOLD + YELLOW) << "\n\n";

    int errors = 0, warnings = 0, infos = 0;
    for (const auto& issue : issues) {
        std::string level_str;
        switch (issue.level) {
            case ValidationIssue::ERROR_LEVEL:
                level_str = colorize("[ERROR]", BOLD + RED);
                errors++;
                break;
            case ValidationIssue::WARNING:
                level_str = colorize("[WARN] ", BOLD + YELLOW);
                warnings++;
                break;
            case ValidationIssue::INFO:
                level_str = colorize("[INFO] ", BLUE);
                infos++;
                break;
        }

        std::cout << level_str << " [" << issue.section << "] " << issue.key << ": " << issue.message << "\n";
    }

    std::cout << "\n" << colorize("Summary: ", BOLD)
              << colorize(std::to_string(errors) + " Errors", errors > 0 ? BOLD + RED : GREEN) << ", "
              << colorize(std::to_string(warnings) + " Warnings", warnings > 0 ? BOLD + YELLOW : GREEN) << ", "
              << std::to_string(infos) << " Info messages.\n";

    return (errors == 0);
}

void CliUI::run_interactive_menu(IniParser& parser, ParamConfig& config, const std::string& filename) {
    while (true) {
        print_banner();
        std::cout << colorize("File: ", BOLD) << filename << "\n\n";
        std::cout << colorize("Interactive Menu Options:\n", BOLD + YELLOW);
        std::cout << "  1. View All Parameters\n";
        std::cout << "  2. Edit a Parameter Key\n";
        std::cout << "  3. Change Controller Preset (IC Type & Mode)\n";
        std::cout << "  4. Validate Parameters\n";
        std::cout << "  5. Save to File\n";
        std::cout << "  6. Exit\n\n";
        std::cout << colorize("Select option (1-6): ", BOLD);

        int choice = 0;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 1) {
            display_params(parser, false);
            std::cout << "\nPress Enter to continue...";
            std::cin.ignore(); std::cin.get();
        } else if (choice == 2) {
            auto sections = parser.get_section_names();
            std::cout << "\nAvailable Sections:\n";
            for (size_t i = 0; i < sections.size(); ++i) {
                std::cout << "  " << (i + 1) << ". " << sections[i] << "\n";
            }
            std::cout << "Select section number: ";
            size_t sec_idx = 0;
            if (std::cin >> sec_idx && sec_idx >= 1 && sec_idx <= sections.size()) {
                std::string sec_name = sections[sec_idx - 1];
                auto entries = parser.get_section_entries(sec_name);
                std::cout << "\nKeys in [" << sec_name << "]:\n";
                for (size_t j = 0; j < entries.size(); ++j) {
                    std::cout << "  " << (j + 1) << ". " << entries[j].first << " = " << entries[j].second << "\n";
                }
                std::cout << "Select key number to edit (or 0 for new key): ";
                size_t key_idx = 0;
                if (std::cin >> key_idx) {
                    std::string key_name, new_val;
                    if (key_idx >= 1 && key_idx <= entries.size()) {
                        key_name = entries[key_idx - 1].first;
                    } else if (key_idx == 0) {
                        std::cout << "Enter new key name: ";
                        std::cin >> key_name;
                    }
                    if (!key_name.empty()) {
                        std::cout << "Enter new value for " << key_name << ": ";
                        std::cin.ignore();
                        std::getline(std::cin, new_val);
                        parser.set_string(sec_name, key_name, new_val);
                        std::cout << colorize("Updated " + sec_name + "." + key_name + " = " + new_val, GREEN) << "\n";
                    }
                }
            }
            std::cout << "\nPress Enter to continue...";
            std::cin.ignore(); std::cin.get();
        } else if (choice == 3) {
            std::string ic, vid, pid;
            int mode = 3;
            std::cout << "Enter IC Controller (e.g., PS2251-07): ";
            std::cin >> ic;
            std::cout << "Enter Partition Mode (3, 7, 8, 12, 13, 14, 21): ";
            std::cin >> mode;
            std::cout << "Enter USB VID (4 hex digits, e.g. 13FE): ";
            std::cin >> vid;
            std::cout << "Enter USB PID (4 hex digits, e.g. 3E00): ";
            std::cin >> pid;
            config.apply_preset(parser, ic, mode, vid, pid);
            std::cout << colorize("Preset applied for " + ic + " (Mode " + std::to_string(mode) + ")", GREEN) << "\n";
            std::cout << "\nPress Enter to continue...";
            std::cin.ignore(); std::cin.get();
        } else if (choice == 4) {
            auto issues = config.validate(parser);
            print_validation_report(issues);
            std::cout << "\nPress Enter to continue...";
            std::cin.ignore(); std::cin.get();
        } else if (choice == 5) {
            if (parser.save_to_file(filename)) {
                std::cout << colorize("Successfully saved parameters to " + filename, BOLD + GREEN) << "\n";
            } else {
                std::cout << colorize("Failed to write to file " + filename, BOLD + RED) << "\n";
            }
            std::cout << "\nPress Enter to continue...";
            std::cin.ignore(); std::cin.get();
        } else if (choice == 6) {
            break;
        }
    }
}

} // namespace Phison
