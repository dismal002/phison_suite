#ifndef CLI_UI_HPP
#define CLI_UI_HPP

#include "ini_parser.hpp"
#include "param_config.hpp"
#include <string>

namespace Phison {

class CliUI {
public:
    static void print_banner();
    static void print_help(const std::string& prog_name);

    static void display_params(const IniParser& parser, bool use_json = false);

    static bool print_validation_report(const std::vector<ValidationIssue>& issues);

    static void run_interactive_menu(IniParser& parser, ParamConfig& config, const std::string& filename);

private:
    static std::string colorize(const std::string& text, const std::string& color_code);
};

} // namespace Phison

#endif // CLI_UI_HPP
