#include "chip_timing.hpp"
#include <cstring>
#include <algorithm>
#include <cctype>

namespace Phison {

ChipTimingManager::ChipTimingManager() {
    initialize_default_timing_table();
}

static std::string to_upper_str(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::toupper(c); });
    return s;
}

const char* ChipTimingManager::controller_to_string(ControllerModel model) {
    switch (model) {
        case ControllerModel::PS2251_33: return "PS2251-33";
        case ControllerModel::PS2251_50: return "PS2251-50";
        case ControllerModel::PS2251_60: return "PS2251-60";
        case ControllerModel::PS2251_61: return "PS2251-61";
        case ControllerModel::PS2251_67: return "PS2251-67";
        case ControllerModel::PS2251_68: return "PS2251-68";
        case ControllerModel::PS2251_01: return "PS2251-01";
        case ControllerModel::PS2251_03: return "PS2251-03";
        case ControllerModel::PS2251_07: return "PS2251-07";
        case ControllerModel::PS2251_08: return "PS2251-08";
        case ControllerModel::PS2251_09: return "PS2251-09";
        case ControllerModel::PS2251_11: return "PS2251-11";
        case ControllerModel::PS2309_19: return "PS2309/19";
        default:                         return "UNKNOWN";
    }
}

ControllerModel ChipTimingManager::parse_controller_model(const std::string &model_str) {
    std::string s = to_upper_str(model_str);
    if (s.find("2267") != std::string::npos || s.find("67") != std::string::npos) return ControllerModel::PS2251_67;
    if (s.find("2268") != std::string::npos || s.find("68") != std::string::npos) return ControllerModel::PS2251_68;
    if (s.find("2303") != std::string::npos || s.find("03") != std::string::npos) return ControllerModel::PS2251_03;
    if (s.find("2307") != std::string::npos || s.find("07") != std::string::npos) return ControllerModel::PS2251_07;
    if (s.find("2309") != std::string::npos || s.find("2319") != std::string::npos || s.find("09") != std::string::npos) return ControllerModel::PS2309_19;
    return ControllerModel::UNKNOWN;
}

std::optional<ChipTimingParams> ChipTimingManager::lookup_timing(uint8_t maker_id, uint8_t device_id, ControllerModel controller) {
    for (const auto &entry : m_timing_table) {
        if (entry.maker_id == maker_id && entry.device_id == device_id) {
            if (controller == ControllerModel::UNKNOWN || entry.controller == controller || entry.controller == ControllerModel::UNKNOWN) {
                return entry;
            }
        }
    }
    return std::nullopt;
}

bool ChipTimingManager::validate_flash_id(const uint8_t *flash_id, size_t id_len, ChipTimingParams &out_params) {
    if (!flash_id || id_len < 2) return false;

    uint8_t maker = flash_id[0];
    uint8_t device = flash_id[1];

    auto match = lookup_timing(maker, device, ControllerModel::UNKNOWN);
    if (match) {
        out_params = *match;
        return true;
    }
    return false;
}

void ChipTimingManager::initialize_default_timing_table() {
    m_timing_table.clear();

    // 1. Toshiba 19nm / 15nm MLC NAND (Maker 0x98, Device 0xD7)
    {
        ChipTimingParams t;
        t.maker_id = 0x98;
        t.device_id = 0xD7;
        t.part_name = "Toshiba 19nm MLC (TC58TEG6DKBTA00)";
        t.controller = ControllerModel::PS2251_07;
        t.page_size_bytes = 16384;
        t.block_size_pages = 256;
        t.total_blocks = 4096;
        t.ecc_bits_required = 40;
        t.bus_width_bits = 8;
        t.payload_size = TIMING_PAYLOAD_N1_SIZE;
        // Hardware binary timing payload default
        t.raw_payload[0] = 0x98;
        t.raw_payload[1] = 0xD7;
        t.raw_payload[2] = 0x94;
        t.raw_payload[3] = 0x93;
        t.raw_payload[4] = 0x76;
        t.raw_payload[5] = 0xD7;
        m_timing_table.push_back(t);
    }

    // 2. SanDisk 19nm eMMC/MLC NAND (Maker 0x45, Device 0xDE)
    {
        ChipTimingParams t;
        t.maker_id = 0x45;
        t.device_id = 0xDE;
        t.part_name = "SanDisk 19nm MLC (SDTNQCAMA-016G)";
        t.controller = ControllerModel::PS2251_67;
        t.page_size_bytes = 8192;
        t.block_size_pages = 128;
        t.total_blocks = 2048;
        t.ecc_bits_required = 24;
        t.bus_width_bits = 8;
        t.payload_size = TIMING_PAYLOAD_N_SIZE;
        t.raw_payload[0] = 0x45;
        t.raw_payload[1] = 0xDE;
        t.raw_payload[2] = 0x94;
        t.raw_payload[3] = 0x93;
        m_timing_table.push_back(t);
    }

    // 3. Micron 16nm MLC / TLC (Maker 0x2C, Device 0x84)
    {
        ChipTimingParams t;
        t.maker_id = 0x2C;
        t.device_id = 0x84;
        t.part_name = "Micron 16nm MLC (MT29F128G08CBCBB)";
        t.controller = ControllerModel::PS2251_03;
        t.page_size_bytes = 16384;
        t.block_size_pages = 256;
        t.total_blocks = 4096;
        t.ecc_bits_required = 56;
        t.bus_width_bits = 8;
        t.payload_size = TIMING_PAYLOAD_N1_SIZE;
        t.raw_payload[0] = 0x2C;
        t.raw_payload[1] = 0x84;
        t.raw_payload[2] = 0x64;
        t.raw_payload[3] = 0x3C;
        m_timing_table.push_back(t);
    }

    // 4. SK Hynix 16nm MLC (Maker 0xAD, Device 0xDE)
    {
        ChipTimingParams t;
        t.maker_id = 0xAD;
        t.device_id = 0xDE;
        t.part_name = "SK Hynix 16nm MLC (H27UCG8T2ETR)";
        t.controller = ControllerModel::PS2251_68;
        t.page_size_bytes = 8192;
        t.block_size_pages = 256;
        t.total_blocks = 2048;
        t.ecc_bits_required = 40;
        t.bus_width_bits = 8;
        t.payload_size = TIMING_PAYLOAD_N_SIZE;
        t.raw_payload[0] = 0xAD;
        t.raw_payload[1] = 0xDE;
        m_timing_table.push_back(t);
    }

    // 5. Samsung 21nm MLC (Maker 0xEC, Device 0xD7)
    {
        ChipTimingParams t;
        t.maker_id = 0xEC;
        t.device_id = 0xD7;
        t.part_name = "Samsung 21nm MLC (K9GAG08U0E)";
        t.controller = ControllerModel::PS2309_19;
        t.page_size_bytes = 8192;
        t.block_size_pages = 128;
        t.total_blocks = 4096;
        t.ecc_bits_required = 24;
        t.bus_width_bits = 8;
        t.payload_size = TIMING_PAYLOAD_N_SIZE;
        t.raw_payload[0] = 0xEC;
        t.raw_payload[1] = 0xD7;
        m_timing_table.push_back(t);
    }
}

} // namespace Phison
