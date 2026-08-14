#ifndef ISP_FLASHER_HPP
#define ISP_FLASHER_HPP

#include "phison_scsi.hpp"
#include <string>
#include <vector>
#include <cstdint>

namespace Phison {

struct FirmwareHeader {
    uint32_t signature;
    uint32_t length;
    uint16_t version;
    uint16_t controller_code;
    uint32_t checksum;
    bool is_valid;
};

class IspFlasher {
public:
    explicit IspFlasher(PhisonScsi& scsi);

    static bool load_binary_file(const std::string& filepath, std::vector<uint8_t>& out_buffer);
    static FirmwareHeader parse_firmware_header(const std::vector<uint8_t>& buffer);

    bool download_burner(const std::string& burner_path);
    bool download_firmware(const std::string& fw_path);
    bool execute_jump_to_isp();
    bool verify_isp_running();

private:
    PhisonScsi& scsi_;

    bool send_firmware_chunks(uint8_t opcode, const std::vector<uint8_t>& data);
};

} // namespace Phison

#endif // ISP_FLASHER_HPP
