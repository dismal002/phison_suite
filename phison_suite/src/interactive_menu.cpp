#include "suite_common.hpp"
#include <iostream>
#include <string>
#include <limits>

namespace Suite {

int run_subcommand_getinfo(int argc, char **argv);
int run_subcommand_param(int argc, char **argv);
int run_subcommand_sort(int argc, char **argv);
int run_subcommand_flash(int argc, char **argv);
int run_subcommand_auto(int argc, char **argv);

int run_interactive_menu() {
    while (true) {
        print_banner();
        std::cout << ANSI_BOLD << "FACTORY OPERATOR CONTROL MENU" << ANSI_RESET << "\n"
                  << "---------------------------------------------------------\n"
                  << "  [1] Scan Connected Devices & Query Drive Info (getinfo)\n"
                  << "  [2] Create or Edit Parameter Configuration (edit)\n"
                  << "  [3] Run Flash Memory Pretest & Bad Block Sorting (sort)\n"
                  << "  [4] Flash Controller ISP Firmware & ID Block (flash)\n"
                  << "  [5] Run Full End-to-End Automated Pipeline (auto)\n"
                  << "  [6] Display Version & Hardware Compatibility\n"
                  << "  [0] Exit Suite\n"
                  << "---------------------------------------------------------\n"
                  << ANSI_CYAN << "Select an option [0-6]: " << ANSI_RESET;

        int choice = -1;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        char *dummy_argv[10];
        char dummy_prog[] = "phison_suite";
        dummy_argv[0] = dummy_prog;

        switch (choice) {
            case 1: {
                char arg_scan[] = "--scan";
                dummy_argv[1] = arg_scan;
                run_subcommand_getinfo(2, dummy_argv);
                break;
            }
            case 2: {
                char arg_list[] = "--list";
                dummy_argv[1] = arg_list;
                run_subcommand_param(2, dummy_argv);
                break;
            }
            case 3: {
                dummy_argv[1] = nullptr;
                run_subcommand_sort(1, dummy_argv);
                break;
            }
            case 4: {
                char arg_dry[] = "--dry-run";
                dummy_argv[1] = arg_dry;
                run_subcommand_flash(2, dummy_argv);
                break;
            }
            case 5: {
                dummy_argv[1] = nullptr;
                run_subcommand_auto(1, dummy_argv);
                break;
            }
            case 6: {
                print_version();
                break;
            }
            case 0:
                std::cout << ANSI_GREEN << "\nExiting Phison Factory Suite. Goodbye!\n" << ANSI_RESET;
                return 0;
            default:
                std::cout << ANSI_RED << "Invalid choice. Please enter a number between 0 and 6.\n" << ANSI_RESET;
                break;
        }

        std::cout << "\nPress Enter to return to main menu...";
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cin.get();
    }
}

} // namespace Suite
