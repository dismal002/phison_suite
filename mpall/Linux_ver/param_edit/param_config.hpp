#ifndef PARAM_CONFIG_HPP
#define PARAM_CONFIG_HPP

#include "ini_parser.hpp"
#include <string>
#include <vector>
#include <cstdint>

namespace Phison {

struct UsbDescriptorInfo {
    uint16_t vid{0x13FE};
    uint16_t pid{0x3E00};
    uint16_t bcd_device{0x0100};
    uint16_t bcd_usb{0x0200};
    std::string product_name;
    std::string manufacturer_name;
    std::string serial_number;
};

struct ValidationIssue {
    enum Level { INFO, WARNING, ERROR_LEVEL };
    Level level;
    std::string section;
    std::string key;
    std::string message;
};

class ParamConfig {
public:
    ParamConfig();

    static const std::vector<std::string>& get_supported_ics();
    static bool is_valid_ic(const std::string& ic);
    static uint16_t get_ic_controller_code(const std::string& ic);

    static const std::vector<int>& get_supported_modes();
    static bool is_valid_mode(int mode);

    void apply_preset(IniParser& parser, const std::string& ic_type, int mode = 3, const std::string& vid = "13FE", const std::string& pid = "3E00");

    std::vector<ValidationIssue> validate(const IniParser& parser) const;

    static bool is_hex_4digit(const std::string& str);

    static UsbDescriptorInfo build_usb_string_data(const IniParser& parser);
};

} // namespace Phison

#endif // PARAM_CONFIG_HPP
