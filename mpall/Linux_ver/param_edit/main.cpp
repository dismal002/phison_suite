#include "ini_parser.hpp"
#include "param_config.hpp"
#include "cli_ui.hpp"
#include <iostream>
#include <string>
#include <vector>

using namespace Phison;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        CliUI::print_help(argv[0]);
        return 1;
    }

    std::string cmd = argv[1];
    if (cmd == "--help" || cmd == "-h") {
        CliUI::print_help(argv[0]);
        return 0;
    }

    std::string filename = "";
    std::string ic_opt = "PS2251-07";
    int mode_opt = 3;
    std::string vid_opt = "13FE";
    std::string pid_opt = "3E00";

    std::vector<std::string> pos_args;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--ic" && i + 1 < argc) {
            ic_opt = argv[++i];
        } else if (arg == "--mode" && i + 1 < argc) {
            mode_opt = std::stoi(argv[++i]);
        } else if (arg == "--vid" && i + 1 < argc) {
            vid_opt = argv[++i];
        } else if (arg == "--pid" && i + 1 < argc) {
            pid_opt = argv[++i];
        } else if (arg[0] != '-') {
            pos_args.push_back(arg);
        }
    }

    ParamConfig config;
    IniParser parser;

    if (cmd == "--show" || cmd == "-s" || cmd == "--json") {
        if (pos_args.empty()) {
            std::cerr << "Error: INI filename required for --show\n";
            return 1;
        }
        filename = pos_args[0];
        if (!parser.load_from_file(filename)) {
            std::cerr << "Error: Unable to load parameter file '" << filename << "'\n";
            return 1;
        }
        bool is_json = (cmd == "--json");
        CliUI::display_params(parser, is_json);
        return 0;
    }

    if (cmd == "--create" || cmd == "-c" || cmd == "--preset" || cmd == "-p") {
        if (pos_args.empty()) {
            std::cerr << "Error: Output INI filename required\n";
            return 1;
        }
        filename = pos_args[0];
        config.apply_preset(parser, ic_opt, mode_opt, vid_opt, pid_opt);
        if (parser.save_to_file(filename)) {
            std::cout << "Successfully created parameter INI file '" << filename
                      << "' with preset for " << ic_opt << " (Mode " << mode_opt << ")\n";
            return 0;
        } else {
            std::cerr << "Error: Failed to create file '" << filename << "'\n";
            return 1;
        }
    }

    if (cmd == "--get" || cmd == "-g") {
        if (pos_args.size() < 3) {
            std::cerr << "Usage: " << argv[0] << " --get <file.ini> <Section> <Key>\n";
            return 1;
        }
        filename = pos_args[0];
        std::string section = pos_args[1];
        std::string key = pos_args[2];
        if (!parser.load_from_file(filename)) {
            std::cerr << "Error: Unable to load parameter file '" << filename << "'\n";
            return 1;
        }
        if (!parser.has_key(section, key)) {
            std::cerr << "Key [" << section << "]." << key << " not found.\n";
            return 1;
        }
        std::cout << parser.get_string(section, key) << "\n";
        return 0;
    }

    if (cmd == "--set" || cmd == "-e") {
        if (pos_args.size() < 4) {
            std::cerr << "Usage: " << argv[0] << " --set <file.ini> <Section> <Key> <Value>\n";
            return 1;
        }
        filename = pos_args[0];
        std::string section = pos_args[1];
        std::string key = pos_args[2];
        std::string val = pos_args[3];

        parser.load_from_file(filename); // Load existing if present
        parser.set_string(section, key, val);
        if (parser.save_to_file(filename)) {
            std::cout << "Updated [" << section << "]." << key << " = " << val << " in '" << filename << "'\n";
            return 0;
        } else {
            std::cerr << "Error: Failed to save to '" << filename << "'\n";
            return 1;
        }
    }

    if (cmd == "--validate" || cmd == "-v") {
        if (pos_args.empty()) {
            std::cerr << "Error: INI filename required for --validate\n";
            return 1;
        }
        filename = pos_args[0];
        if (!parser.load_from_file(filename)) {
            std::cerr << "Error: Unable to load parameter file '" << filename << "'\n";
            return 1;
        }
        auto issues = config.validate(parser);
        bool valid = CliUI::print_validation_report(issues);
        return valid ? 0 : 1;
    }

    if (cmd == "--interactive" || cmd == "-i") {
        if (pos_args.empty()) {
            std::cerr << "Error: INI filename required for --interactive\n";
            return 1;
        }
        filename = pos_args[0];
        parser.load_from_file(filename); // load if exists, or create new in memory
        CliUI::run_interactive_menu(parser, config, filename);
        return 0;
    }

    std::cerr << "Unknown command: " << cmd << "\n";
    CliUI::print_help(argv[0]);
    return 1;
}
