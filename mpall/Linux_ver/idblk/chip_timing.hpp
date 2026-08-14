#ifndef CHIP_TIMING_HPP
#define CHIP_TIMING_HPP

#include <cstdint>
#include <string>
#include <vector>
#include <optional>

namespace Phison {

// Chip Controller Family Identifiers
enum class ControllerModel : uint16_t {
    UNKNOWN     = 0x0000,
    PS2251_33   = 0x3322,
    PS2251_50   = 0x5022,
    PS2251_60   = 0x6022,
    PS2251_61   = 0x6122,
    PS2251_67   = 0x6722,
    PS2251_68   = 0x6822,
    PS2251_01   = 0x0123,
    PS2251_03   = 0x0323,
    PS2251_07   = 0x0723,
    PS2251_08   = 0x0823,
    PS2251_09   = 0x0923,
    PS2251_11   = 0x1123,
    PS2309_19   = 0x1923
};

// Binary Timing Entry Payload sizes (N1 = 0x1c2, N = 0x13f)
constexpr size_t TIMING_PAYLOAD_N_SIZE   = 0x13F;
constexpr size_t TIMING_PAYLOAD_N1_SIZE  = 0x1C2;
constexpr size_t TIMING_PAYLOAD_MAX_SIZE = 512;

// Chip-specific Binary Timing Parameter Payload
struct ChipTimingParams {
    uint8_t  maker_id{0};
    uint8_t  device_id{0};
    uint64_t extended_id{0};
    std::string part_name;
    ControllerModel controller{ControllerModel::UNKNOWN};
    
    // Hardware NAND Geometry
    uint32_t page_size_bytes{0};
    uint32_t block_size_pages{0};
    uint32_t total_blocks{0};
    uint8_t  ecc_bits_required{0};
    uint8_t  bus_width_bits{8};
    
    // Raw preserved hardware binary timing payload for low-level controller programming
    size_t   payload_size{0};
    uint8_t  raw_payload[TIMING_PAYLOAD_MAX_SIZE]{0};
};

class ChipTimingManager {
public:
    ChipTimingManager();
    ~ChipTimingManager() = default;

    // Lookup timing parameters by NAND Maker ID and Device ID
    std::optional<ChipTimingParams> lookup_timing(uint8_t maker_id, uint8_t device_id, ControllerModel controller);

    // Validate a 6-byte raw Flash ID against the timing database
    bool validate_flash_id(const uint8_t *flash_id, size_t id_len, ChipTimingParams &out_params);

    // Helper: Controller enum to human-readable string
    static const char* controller_to_string(ControllerModel model);

    // Helper: Parse string to Controller enum
    static ControllerModel parse_controller_model(const std::string &model_str);

private:
    std::vector<ChipTimingParams> m_timing_table;
    void initialize_default_timing_table();
};

} // namespace Phison

#endif // CHIP_TIMING_HPP
