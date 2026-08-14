#ifndef IDBLOCK_WRITER_HPP
#define IDBLOCK_WRITER_HPP

#include "phison_scsi.hpp"
#include "ini_parser.hpp"
#include <string>
#include <cstdint>

namespace Phison {

#pragma pack(push, 1)
struct PhisonIDBlock {
    char     signature[4];       // "IDBK"
    uint16_t version;            // 0x0100
    uint16_t vid;
    uint16_t pid;
    uint16_t bcd_device;
    char     vendor_id[8];
    char     product_id[16];
    char     product_rev[4];
    char     serial_number[32];
    char     ic_type[16];
    uint8_t  flash_id[12];
    uint8_t  channel_count;
    uint8_t  ce_count;
    uint32_t page_size;
    uint32_t pages_per_block;
    uint8_t  mode;
    uint8_t  reserved[398];     // Total 512 bytes
};
#pragma pack(pop)

class IdBlockWriter {
public:
    explicit IdBlockWriter(PhisonScsi& scsi);

    PhisonIDBlock build_id_block(const IniParser& ini, const DeviceTargetInfo& dev_info, const std::string& serial_number);

    bool write_id_block(const PhisonIDBlock& block);
    bool read_id_block(PhisonIDBlock& block);

    static std::string generate_next_serial(const std::string& current_sn);

private:
    PhisonScsi& scsi_;
};

} // namespace Phison

#endif // IDBLOCK_WRITER_HPP
