#ifndef CONTROLLER_GUARD_HPP
#define CONTROLLER_GUARD_HPP

#include <string>
#include <vector>
#include <cstdint>

namespace Suite {

enum PhisonGeneration {
    GEN_UNKNOWN = 0,
    GEN_LEGACY_USB2,   // PS2251-32, 33, 38, 50, 60, 61, 67, 68
    GEN_MODERN_USB3    // PS2251-01, 02, 03, 07, 08, 09, 11, PS2309, 2319
};

class ControllerGuard {
public:
    static PhisonGeneration get_generation(const std::string &model_str);
    static PhisonGeneration get_firmware_generation(const std::string &filepath);
    static const char* generation_to_string(PhisonGeneration gen);

    static bool is_model_compatible(const std::string &detected_model, const std::string &target_ic_type);

    static bool validate_flashing_safety(
        const std::string &detected_model,
        const std::string &ini_ic_type,
        const std::string &burner_file,
        const std::string &fw_file,
        bool force_override,
        std::string &out_reason
    );

    static bool validate_sorting_safety(
        const std::string &detected_model,
        uint16_t sorting_model_hex,
        bool force_override,
        std::string &out_reason
    );
};

} // namespace Suite

#endif // CONTROLLER_GUARD_HPP
