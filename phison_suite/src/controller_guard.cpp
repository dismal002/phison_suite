#include "controller_guard.hpp"
#include "suite_common.hpp"
#include <algorithm>
#include <cctype>
#include <sstream>

namespace Suite {

static std::string to_upper(std::string str) {
    std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c){ return std::toupper(c); });
    return str;
}

PhisonGeneration ControllerGuard::get_generation(const std::string &model_str) {
    std::string s = to_upper(model_str);
    if (s.empty()) return GEN_UNKNOWN;

    // Legacy USB 2.0 Controllers
    if (s.find("2267") != std::string::npos || s.find("2268") != std::string::npos ||
        s.find("2250") != std::string::npos || s.find("2260") != std::string::npos ||
        s.find("2261") != std::string::npos || s.find("2233") != std::string::npos ||
        s.find("2232") != std::string::npos || s.find("2238") != std::string::npos ||
        s.find("2240") != std::string::npos || s.find("PS2251-67") != std::string::npos ||
        s.find("PS2251-68") != std::string::npos || s.find("PS2251-50") != std::string::npos ||
        s.find("PS2251-60") != std::string::npos || s.find("PS2251-33") != std::string::npos) {
        return GEN_LEGACY_USB2;
    }

    // Modern USB 3.0 Controllers
    if (s.find("2303") != std::string::npos || s.find("2307") != std::string::npos ||
        s.find("2309") != std::string::npos || s.find("2319") != std::string::npos ||
        s.find("2203") != std::string::npos || s.find("2207") != std::string::npos ||
        s.find("2209") != std::string::npos || s.find("2241") != std::string::npos ||
        s.find("PS2251-03") != std::string::npos || s.find("PS2251-07") != std::string::npos ||
        s.find("PS2251-09") != std::string::npos || s.find("PS2251-01") != std::string::npos ||
        s.find("PS2251-08") != std::string::npos || s.find("PS2251-11") != std::string::npos) {
        return GEN_MODERN_USB3;
    }

    return GEN_UNKNOWN;
}

PhisonGeneration ControllerGuard::get_firmware_generation(const std::string &filepath) {
    std::string s = to_upper(filepath);
    size_t last_slash = s.find_last_of("/\\");
    if (last_slash != std::string::npos) {
        s = s.substr(last_slash + 1);
    }

    if (s.rfind("BN67", 0) == 0 || s.rfind("FW67", 0) == 0 ||
        s.rfind("BN68", 0) == 0 || s.rfind("FW68", 0) == 0 ||
        s.rfind("BN50", 0) == 0 || s.rfind("FW50", 0) == 0 ||
        s.rfind("BN60", 0) == 0 || s.rfind("FW60", 0) == 0) {
        return GEN_LEGACY_USB2;
    }

    if (s.rfind("BN03", 0) == 0 || s.rfind("FW03", 0) == 0 ||
        s.rfind("BN07", 0) == 0 || s.rfind("FW07", 0) == 0 ||
        s.rfind("BN08", 0) == 0 || s.rfind("FW08", 0) == 0 ||
        s.rfind("BN09", 0) == 0 || s.rfind("FW09", 0) == 0 ||
        s.rfind("BN11", 0) == 0 || s.rfind("FW11", 0) == 0) {
        return GEN_MODERN_USB3;
    }

    return GEN_UNKNOWN;
}

const char* ControllerGuard::generation_to_string(PhisonGeneration gen) {
    switch (gen) {
        case GEN_LEGACY_USB2: return "Legacy USB 2.0 Generation (e.g. PS2251-67 / PS2251-68)";
        case GEN_MODERN_USB3: return "Modern USB 3.0 Generation (e.g. PS2251-07 / PS2251-03)";
        default: return "Unknown / Generic Controller Generation";
    }
}

bool ControllerGuard::is_model_compatible(const std::string &detected_model, const std::string &target_ic_type) {
    PhisonGeneration gen_det = get_generation(detected_model);
    PhisonGeneration gen_tgt = get_generation(target_ic_type);

    if (gen_det != GEN_UNKNOWN && gen_tgt != GEN_UNKNOWN && gen_det != gen_tgt) {
        return false;
    }
    return true;
}

bool ControllerGuard::validate_flashing_safety(
    const std::string &detected_model,
    const std::string &ini_ic_type,
    const std::string &burner_file,
    const std::string &fw_file,
    bool force_override,
    std::string &out_reason
) {
    std::ostringstream ss;
    PhisonGeneration gen_det = get_generation(detected_model);
    PhisonGeneration gen_ini = get_generation(ini_ic_type);
    PhisonGeneration gen_burner = get_firmware_generation(burner_file);
    PhisonGeneration gen_fw = get_firmware_generation(fw_file);

    bool MismatchFound = false;

    if (gen_det != GEN_UNKNOWN && gen_ini != GEN_UNKNOWN && gen_det != gen_ini) {
        ss << "Target drive model is detected as [" << detected_model << "] (" << generation_to_string(gen_det) 
           << "), but INI configuration specifies IC Type [" << ini_ic_type << "] (" << generation_to_string(gen_ini) << ").\n";
        MismatchFound = true;
    }

    if (gen_det != GEN_UNKNOWN && gen_burner != GEN_UNKNOWN && gen_det != gen_burner) {
        ss << "Target drive model is [" << detected_model << "] (" << generation_to_string(gen_det) 
           << "), but Burner firmware binary [" << burner_file << "] belongs to (" << generation_to_string(gen_burner) << ").\n";
        MismatchFound = true;
    }

    if (gen_det != GEN_UNKNOWN && gen_fw != GEN_UNKNOWN && gen_det != gen_fw) {
        ss << "Target drive model is [" << detected_model << "] (" << generation_to_string(gen_det) 
           << "), but ISP firmware binary [" << fw_file << "] belongs to (" << generation_to_string(gen_fw) << ").\n";
        MismatchFound = true;
    }

    if (MismatchFound) {
        ss << "Flashing mismatched generation code can brick or corrupt controller hardware!";
        out_reason = ss.str();
        if (!force_override) {
            return false;
        }
        log_warn("Safety guard override active (--force-generation). Proceeding despite generation mismatch warning!");
        return true;
    }

    return true;
}

bool ControllerGuard::validate_sorting_safety(
    const std::string &detected_model,
    uint16_t sorting_model_hex,
    bool force_override,
    std::string &out_reason
) {
    PhisonGeneration gen_det = get_generation(detected_model);
    PhisonGeneration gen_sort = GEN_UNKNOWN;

    if (sorting_model_hex == 0x2267 || sorting_model_hex == 0x2268 || sorting_model_hex == 0x2250 || sorting_model_hex == 0x2260) {
        gen_sort = GEN_LEGACY_USB2;
    } else if (sorting_model_hex == 0x2303 || sorting_model_hex == 0x2307 || sorting_model_hex == 0x2309 || sorting_model_hex == 0x2319) {
        gen_sort = GEN_MODERN_USB3;
    }

    if (gen_det != GEN_UNKNOWN && gen_sort != GEN_UNKNOWN && gen_det != gen_sort) {
        std::ostringstream ss;
        ss << "Drive detected as [" << detected_model << "] (" << generation_to_string(gen_det)
           << "), but requested sorting algorithm ID [0x" << std::hex << sorting_model_hex << std::dec 
           << "] is designed for (" << generation_to_string(gen_sort) << ").";
        out_reason = ss.str();
        if (!force_override) {
            return false;
        }
        log_warn("Safety guard override active (--force-generation). Proceeding despite sorting algorithm mismatch!");
        return true;
    }

    return true;
}

} // namespace Suite
