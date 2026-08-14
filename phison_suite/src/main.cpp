#include "suite_common.hpp"
#include "controller_guard.hpp"
#include <iostream>
#include <string>
#include <cstring>

namespace Suite {
int run_subcommand_getinfo(int argc, char **argv);
int run_subcommand_param(int argc, char **argv);
int run_subcommand_sort(int argc, char **argv);
int run_subcommand_flash(int argc, char **argv);
int run_subcommand_auto(int argc, char **argv);
int run_interactive_menu();
}

void print_suite_usage(const char *prog_name) {
    Suite::print_banner();
    std::cout << ANSI_BOLD << "USAGE:" << ANSI_RESET << "\n"
              << "  " << prog_name << " <subcommand> [options]\n"
              << "  " << prog_name << " menu            (Launch interactive TUI control panel)\n\n"
              << ANSI_BOLD << "AVAILABLE SUBCOMMANDS:" << ANSI_RESET << "\n"
              << "  " << ANSI_GREEN << "scan / getinfo" << ANSI_RESET << "   Query connected drive status, controller model & metadata\n"
              << "  " << ANSI_GREEN << "edit" << ANSI_RESET << "           Read, edit, validate or generate Phison MP INI files\n"
              << "  " << ANSI_GREEN << "sort" << ANSI_RESET << "           Run flash pretest & bad block BIN classification\n"
              << "  " << ANSI_GREEN << "flash" << ANSI_RESET << "          Download ISP burner & flash low-level Mass Production image\n"
              << "  " << ANSI_GREEN << "auto" << ANSI_RESET << "           Execute complete automated factory pipeline\n"
              << "  " << ANSI_GREEN << "menu" << ANSI_RESET << "           Interactive terminal UI for factory operators\n\n"
              << ANSI_BOLD << "GLOBAL OPTIONS:" << ANSI_RESET << "\n"
              << "  -h, --help       Show this usage menu\n"
              << "  -V, --version    Show suite version & supported hardware list\n\n"
              << ANSI_BOLD << "EXAMPLES:" << ANSI_RESET << "\n"
              << "  " << prog_name << " getinfo --scan\n"
              << "  " << prog_name << " edit --ini ./MP_PS2251-07.ini --validate\n"
              << "  " << prog_name << " flash --ini ./MP_PS2251-07.ini --device /dev/sg1\n"
              << "  " << prog_name << " auto --ini ./MP.ini --dry-run\n"
              << "  " << prog_name << " menu\n\n";
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        return Suite::run_interactive_menu();
    }

    std::string subcmd = argv[1];

    if (subcmd == "-h" || subcmd == "--help" || subcmd == "help") {
        print_suite_usage(argv[0]);
        return 0;
    }

    if (subcmd == "-V" || subcmd == "--version" || subcmd == "version") {
        Suite::print_version();
        return 0;
    }

    if (subcmd == "menu" || subcmd == "tui") {
        return Suite::run_interactive_menu();
    }

    if (subcmd == "scan" || subcmd == "getinfo" || subcmd == "info") {
        return Suite::run_subcommand_getinfo(argc - 1, argv + 1);
    }

    if (subcmd == "edit" || subcmd == "param" || subcmd == "ini") {
        return Suite::run_subcommand_param(argc - 1, argv + 1);
    }

    if (subcmd == "sort" || subcmd == "sorting" || subcmd == "pretest") {
        return Suite::run_subcommand_sort(argc - 1, argv + 1);
    }

    if (subcmd == "flash" || subcmd == "massproduction") {
        return Suite::run_subcommand_flash(argc - 1, argv + 1);
    }

    if (subcmd == "auto" || subcmd == "run") {
        return Suite::run_subcommand_auto(argc - 1, argv + 1);
    }

    std::cerr << ANSI_RED << "Unknown subcommand: '" << subcmd << "'\n" << ANSI_RESET;
    print_suite_usage(argv[0]);
    return 1;
}
