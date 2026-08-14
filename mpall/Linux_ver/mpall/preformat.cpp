#include "preformat.hpp"
#include <cstring>
#include <iostream>
#include <unistd.h>

namespace Phison {

Preformat::Preformat(PhisonScsi& scsi)
    : scsi_(scsi) {}

bool Preformat::execute_low_level_erase() {
    uint8_t dummy[512];
    std::memset(dummy, 0, sizeof(dummy));

    // Opcode 0x06 Subcode 0x0E triggers Phison Preformat / Block Erase sequence
    uint8_t cdb[12] = {0x06, 0x0E, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    if (scsi_.send_cmd(cdb, 12, dummy, 512, SG_DXFER_FROM_DEV, nullptr, 30000) != 0) {
        return false;
    }

    usleep(200000); // 200ms settling time
    return true;
}

bool Preformat::create_mbr_partition_table(uint64_t total_sectors, int file_system) {
    uint8_t mbr[512];
    std::memset(mbr, 0, sizeof(mbr));

    // Boot signature
    mbr[510] = 0x55;
    mbr[511] = 0xAA;

    // Partition entry 1 at offset 446 (0x1BE)
    uint8_t *part = &mbr[0x1BE];
    part[0] = 0x80; // Bootable / Active
    part[1] = 0x01; // Starting Head
    part[2] = 0x01; // Starting Sector (1)
    part[3] = 0x00; // Starting Cylinder (0)

    uint8_t sys_type = (file_system == 1) ? 0x06 : 0x0C; // 0x06=FAT16, 0x0C=FAT32 LBA
    part[4] = sys_type;

    part[5] = 0xFE; // Ending Head
    part[6] = 0xFF; // Ending Sector
    part[7] = 0xFF; // Ending Cylinder

    uint32_t start_lba = 63;
    uint32_t num_sectors = (total_sectors > 63) ? static_cast<uint32_t>(total_sectors - 63) : 0;

    part[8] = start_lba & 0xFF;
    part[9] = (start_lba >> 8) & 0xFF;
    part[10] = (start_lba >> 16) & 0xFF;
    part[11] = (start_lba >> 24) & 0xFF;

    part[12] = num_sectors & 0xFF;
    part[13] = (num_sectors >> 8) & 0xFF;
    part[14] = (num_sectors >> 16) & 0xFF;
    part[15] = (num_sectors >> 24) & 0xFF;

    // Write MBR to LBA 0 using vendor command 0xD6 / SCSI WRITE
    return scsi_.send_vendor_data(0xD6, 0x00, mbr, 512);
}

bool Preformat::execute_high_level_format(int file_system, const std::string& volume_label) {
    uint64_t total_bytes = 0;
    scsi_.query_capacity(total_bytes);
    uint64_t total_sectors = total_bytes / 512;

    if (total_sectors == 0) {
        total_sectors = 15625000; // Default 8GB sector count
    }

    if (!create_mbr_partition_table(total_sectors, file_system)) {
        return false;
    }

    // Write VBR / Boot sector to LBA 63
    uint8_t vbr[512];
    std::memset(vbr, 0, sizeof(vbr));
    vbr[0] = 0xEB; vbr[1] = 0x58; vbr[2] = 0x90; // JMP instruction
    std::memcpy(&vbr[3], "MSWIN4.1", 8);
    vbr[11] = 0x00; vbr[12] = 0x02; // Bytes per sector = 512
    vbr[13] = 0x20; // Sectors per cluster = 32
    vbr[14] = 0x20; vbr[15] = 0x00; // Reserved sectors = 32
    vbr[16] = 0x02; // Number of FATs = 2

    std::string label = volume_label.empty() ? "USB DISK" : volume_label;
    char label_buf[11];
    std::memset(label_buf, ' ', 11);
    std::memcpy(label_buf, label.c_str(), std::min(label.length(), static_cast<size_t>(11)));
    std::memcpy(&vbr[71], label_buf, 11);

    vbr[510] = 0x55; vbr[511] = 0xAA;

    return scsi_.send_vendor_data(0xD6, 0x3F, vbr, 512);
}

bool Preformat::run_preformat(const PreformatConfig& config) {
    if (config.preformat_type == 0 || config.preformat_type == 1) {
        if (!execute_low_level_erase()) {
            return false;
        }
    }

    return execute_high_level_format(config.file_system, config.volume_label);
}

} // namespace Phison
