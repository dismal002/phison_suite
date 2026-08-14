#include "idblock_writer.hpp"
#include <cstring>
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <sstream>

namespace Phison {

IdBlockWriter::IdBlockWriter(PhisonScsi& scsi)
    : scsi_(scsi) {}

std::string IdBlockWriter::generate_next_serial(const std::string& current_sn) {
    if (current_sn.empty()) return "000000000001";

    size_t len = current_sn.length();
    size_t num_start = len;
    while (num_start > 0 && std::isdigit(current_sn[num_start - 1])) {
        num_start--;
    }

    if (num_start == len) {
        return current_sn + "1";
    }

    std::string prefix = current_sn.substr(0, num_start);
    std::string num_str = current_sn.substr(num_start);
    size_t digits = num_str.length();

    uint64_t val = 0;
    try {
        val = std::stoull(num_str);
    } catch (...) {
        return current_sn + "1";
    }
    val++;

    std::ostringstream ss;
    ss << prefix << std::setw(digits) << std::setfill('0') << val;
    return ss.str();
}

PhisonIDBlock IdBlockWriter::build_id_block(const IniParser& ini, const DeviceTargetInfo& dev_info, const std::string& serial_number) {
    PhisonIDBlock block;
    std::memset(&block, 0, sizeof(block));

    block.signature[0] = 'I';
    block.signature[1] = 'D';
    block.signature[2] = 'B';
    block.signature[3] = 'K';
    block.version = 0x0100;

    std::string vid_str = ini.get_string("Customize Info", "USB VID", "13FE");
    std::string pid_str = ini.get_string("Customize Info", "USB PID", "5200");
    std::string vendor_str = ini.get_string("Customize Info", "String Manufacturer Name", "Phison");
    std::string prod_str = ini.get_string("Customize Info", "String Product Name", "USB DISK");
    std::string rev_str = ini.get_string("Customize Info", "Inquiry Version", "PMAP");
    std::string ic_str = ini.get_string("PenDriveMP", "IC Type", "PS2251-07");

    try {
        block.vid = static_cast<uint16_t>(std::stoul(vid_str, nullptr, 16));
        block.pid = static_cast<uint16_t>(std::stoul(pid_str, nullptr, 16));
    } catch (...) {
        block.vid = 0x13FE;
        block.pid = 0x5200;
    }
    block.bcd_device = 0x0100;

    std::memcpy(block.vendor_id, vendor_str.c_str(), std::min(vendor_str.length(), sizeof(block.vendor_id)));
    std::memcpy(block.product_id, prod_str.c_str(), std::min(prod_str.length(), sizeof(block.product_id)));
    std::memcpy(block.product_rev, rev_str.c_str(), std::min(rev_str.length(), sizeof(block.product_rev)));
    std::memcpy(block.serial_number, serial_number.c_str(), std::min(serial_number.length(), sizeof(block.serial_number) - 1));
    std::memcpy(block.ic_type, ic_str.c_str(), std::min(ic_str.length(), sizeof(block.ic_type) - 1));

    std::memcpy(block.flash_id, dev_info.flash_id, sizeof(block.flash_id));
    block.channel_count = 1;
    block.ce_count = 1;
    block.page_size = 8192;
    block.pages_per_block = 256;
    block.mode = static_cast<uint8_t>(ini.get_int("Extra", "Mode", 3));

    return block;
}

bool IdBlockWriter::write_id_block(const PhisonIDBlock& block) {
    const uint8_t *raw = reinterpret_cast<const uint8_t*>(&block);
    // Opcode 0x06 Subcode 0x0B programs 512-byte ID Block to system block
    return scsi_.send_vendor_data(0x06, 0x0B, raw, 512);
}

bool IdBlockWriter::read_id_block(PhisonIDBlock& block) {
    uint8_t raw[512];
    std::memset(raw, 0, sizeof(raw));
    // Opcode 0x06 Subcode 0x0A reads ID Block from system block
    if (!scsi_.read_vendor_data(0x06, 0x0A, raw, 512)) {
        return false;
    }

    std::memcpy(&block, raw, sizeof(block));
    return (block.signature[0] == 'I' && block.signature[1] == 'D' &&
            block.signature[2] == 'B' && block.signature[3] == 'K');
}

} // namespace Phison
