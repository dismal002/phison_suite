#include "param_config.hpp"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <sys/stat.h>

namespace Phison {

static const std::vector<std::string> SUPPORTED_ICS = {
    "PS2251-01", "PS2251-02", "PS2251-03", "PS2251-06", "PS2251-07",
    "PS2251-12", "PS2251-13", "PS2251-15", "PS2251-16", "PS2251-30",
    "PS2251-33", "PS2251-38", "PS2251-50", "PS2251-60", "PS2251-61",
    "PS2251-62", "PS2251-63", "PS2251-65", "PS2251-67", "PS2251-68",
    "PS2251-73", "PS2251-75", "PS2251-80", "PS2251-83", "PS2251-85", "PS2251-90"
};

static const std::vector<int> SUPPORTED_MODES = { 3, 7, 8, 11, 12, 13, 14, 21 };

ParamConfig::ParamConfig() {}

const std::vector<std::string>& ParamConfig::get_supported_ics() {
    return SUPPORTED_ICS;
}

bool ParamConfig::is_valid_ic(const std::string& ic) {
    std::string ic_upper = ic;
    std::transform(ic_upper.begin(), ic_upper.end(), ic_upper.begin(), ::toupper);
    for (const auto& s : SUPPORTED_ICS) {
        std::string s_upper = s;
        std::transform(s_upper.begin(), s_upper.end(), s_upper.begin(), ::toupper);
        if (ic_upper == s_upper || ic_upper == s_upper.substr(2)) { // handle 2251-07 vs PS2251-07
            return true;
        }
    }
    return false;
}

const std::vector<int>& ParamConfig::get_supported_modes() {
    return SUPPORTED_MODES;
}

bool ParamConfig::is_valid_mode(int mode) {
    return std::find(SUPPORTED_MODES.begin(), SUPPORTED_MODES.end(), mode) != SUPPORTED_MODES.end();
}

uint16_t ParamConfig::get_ic_controller_code(const std::string& ic) {
    std::string s = ic;
    std::transform(s.begin(), s.end(), s.begin(), ::toupper);
    if (s.find("2267") != std::string::npos) return 0x6722;
    if (s.find("2268") != std::string::npos) return 0x6822;
    if (s.find("2303") != std::string::npos || s.find("2251-03") != std::string::npos) return 0x0323;
    if (s.find("2307") != std::string::npos || s.find("2251-07") != std::string::npos) return 0x0723;
    if (s.find("2309") != std::string::npos || s.find("2319") != std::string::npos) return 0x1923;
    return 0x0723; // default fallback
}

UsbDescriptorInfo ParamConfig::build_usb_string_data(const IniParser& parser) {
    UsbDescriptorInfo data;
    std::string vid_str = parser.get_string("Customize Info", "USB VID", "13FE");
    std::string pid_str = parser.get_string("Customize Info", "USB PID", "3E00");
    
    data.product_name = parser.get_string("Customize Info", "String Product Name", "USB Flash");
    data.manufacturer_name = parser.get_string("Customize Info", "String Manufacturer Name", "Phison");

    try { data.vid = static_cast<uint16_t>(std::stoul(vid_str, nullptr, 16)); } catch(...) { data.vid = 0x13FE; }
    try { data.pid = static_cast<uint16_t>(std::stoul(pid_str, nullptr, 16)); } catch(...) { data.pid = 0x3E00; }

    data.bcd_device = 0x0100;
    data.bcd_usb    = 0x0200;

    return data;
}

bool ParamConfig::is_hex_4digit(const std::string& str) {
    std::string s = str;
    if (s.rfind("0x", 0) == 0 || s.rfind("0X", 0) == 0) {
        s = s.substr(2);
    }
    if (s.length() != 4) return false;
    return std::all_of(s.begin(), s.end(), ::isxdigit);
}

static bool file_exists(const std::string& name) {
    struct stat buffer;
    return (stat(name.c_str(), &buffer) == 0);
}

void ParamConfig::apply_preset(IniParser& parser, const std::string& ic_type, int mode, const std::string& vid, const std::string& pid) {
    std::string norm_ic = ic_type;
    std::transform(norm_ic.begin(), norm_ic.end(), norm_ic.begin(), ::toupper);
    if (norm_ic.rfind("PS", 0) != 0) {
        norm_ic = "PS" + norm_ic;
    }

    // PenDriveMP
    parser.set_string("PenDriveMP", "IC Type", norm_ic);
    parser.set_string("PenDriveMP", "Used MPTool", "MPTool_v3.70.0A");

    // Parameter Mark
    parser.set_string("Parameter Mark", "Parameter Type", "1");

    // Special
    parser.set_string("Special", "Hint", "1");
    parser.set_string("Special", "Boot Code", "0");
    parser.set_string("Special", "LED Settings", "1");

    // Customize Info
    parser.set_string("Customize Info", "USB VID", vid.empty() ? "13FE" : vid);
    parser.set_string("Customize Info", "USB PID", pid.empty() ? "3E00" : pid);
    parser.set_string("Customize Info", "String Product Name", "USB Flash Drive");
    parser.set_string("Customize Info", "String Manufacturer Name", "Phison");
    parser.set_string("Customize Info", "Inquiry Version", "PMAP");
    parser.set_string("Customize Info", "FormatType", "0");

    // Configuration
    parser.set_string("Configuration", "Flash", "Auto");
    parser.set_string("Configuration", "Flash Pieces", "1");
    parser.set_string("Configuration", "DefaultPreformat", "1");
    parser.set_string("Configuration", "Hardware Switch", "0");
    parser.set_string("Configuration", "File System 1", "2"); // 2 = FAT32
    parser.set_string("Configuration", "File System 2", "2");
    parser.set_string("Configuration", "Activate partition", "1");
    parser.set_string("Configuration", "AutoFirmware", "1");

    // TestItemOption
    parser.set_string("TestItemOption", "Do Preformat Test", "1");
    parser.set_string("TestItemOption", "Do HW Lock test", "0");

    // Extra
    parser.set_string("Extra", "Mode", std::to_string(mode));

    // Misc
    parser.set_string("Misc", "Volume Label", "USB DISK");
    if (mode == 21 || mode == 7 || mode == 13) {
        parser.set_string("Misc", "CDROM Image", "boot.iso");
        parser.set_string("Configuration", "CDROM Size", "650");
    }

    // Firmware naming defaults per IC code
    std::string ic_code = "33"; // default fallback
    size_t dash = norm_ic.find('-');
    if (dash != std::string::npos && dash + 1 < norm_ic.length()) {
        ic_code = norm_ic.substr(dash + 1);
    }
    parser.set_string("Firmware", "Burner File", "BN" + ic_code + "V101M.BIN");
    parser.set_string("Firmware", "Firmware Name", "FW" + ic_code + "FF01V100.BIN");
    parser.set_string("Firmware", "ISP", "1");
}

std::vector<ValidationIssue> ParamConfig::validate(const IniParser& parser) const {
    std::vector<ValidationIssue> issues;

    // 1. IC Type check
    std::string ic = parser.get_string("PenDriveMP", "IC Type", "");
    if (ic.empty()) {
        issues.push_back({ValidationIssue::ERROR_LEVEL, "PenDriveMP", "IC Type", "IC Type is missing or empty."});
    } else if (!is_valid_ic(ic)) {
        issues.push_back({ValidationIssue::WARNING, "PenDriveMP", "IC Type", "IC Type '" + ic + "' is not in standard Phison IC table."});
    }

    // 2. USB VID / PID check
    std::string vid = parser.get_string("Customize Info", "USB VID", "");
    if (vid.empty()) {
        issues.push_back({ValidationIssue::ERROR_LEVEL, "Customize Info", "USB VID", "USB VID is missing."});
    } else if (!is_hex_4digit(vid)) {
        issues.push_back({ValidationIssue::ERROR_LEVEL, "Customize Info", "USB VID", "USB VID '" + vid + "' must be 4 hex digits (e.g. 13FE)."});
    }

    std::string pid = parser.get_string("Customize Info", "USB PID", "");
    if (pid.empty()) {
        issues.push_back({ValidationIssue::ERROR_LEVEL, "Customize Info", "USB PID", "USB PID is missing."});
    } else if (!is_hex_4digit(pid)) {
        issues.push_back({ValidationIssue::ERROR_LEVEL, "Customize Info", "USB PID", "USB PID '" + pid + "' must be 4 hex digits (e.g. 3E00)."});
    }

    // 3. String Manufacturer and Product length limits
    std::string mfg = parser.get_string("Customize Info", "String Manufacturer Name", "");
    if (mfg.length() > 8) {
        issues.push_back({ValidationIssue::WARNING, "Customize Info", "String Manufacturer Name", "Manufacturer name exceeds standard 8 characters limit (" + std::to_string(mfg.length()) + " chars)."});
    }

    std::string prod = parser.get_string("Customize Info", "String Product Name", "");
    if (prod.length() > 16) {
        issues.push_back({ValidationIssue::WARNING, "Customize Info", "String Product Name", "Product name exceeds standard 16 characters limit (" + std::to_string(prod.length()) + " chars)."});
    }

    // 4. Partition Mode check
    int mode = parser.get_int("Extra", "Mode", 3);
    if (!is_valid_mode(mode)) {
        issues.push_back({ValidationIssue::WARNING, "Extra", "Mode", "Partition Mode '" + std::to_string(mode) + "' is unconventional."});
    }

    // 5. CD-ROM image existence check for CD-ROM modes
    if (mode == 21 || mode == 7 || mode == 13) {
        std::string iso_path = parser.get_string("Misc", "CDROM Image", "");
        if (iso_path.empty()) {
            issues.push_back({ValidationIssue::ERROR_LEVEL, "Misc", "CDROM Image", "Partition Mode " + std::to_string(mode) + " requires a CDROM Image path."});
        } else if (!file_exists(iso_path)) {
            issues.push_back({ValidationIssue::WARNING, "Misc", "CDROM Image", "Specified CDROM ISO image file '" + iso_path + "' does not exist on disk."});
        }
    }

    return issues;
}

} // namespace Phison
