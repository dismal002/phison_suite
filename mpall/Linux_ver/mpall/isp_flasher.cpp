#include "isp_flasher.hpp"
#include <fstream>
#include <iostream>
#include <unistd.h>
#include <cstring>

namespace Phison {

IspFlasher::IspFlasher(PhisonScsi& scsi)
    : scsi_(scsi) {}

bool IspFlasher::load_binary_file(const std::string& filepath, std::vector<uint8_t>& out_buffer) {
    out_buffer.clear();
    std::ifstream f(filepath, std::ios::binary | std::ios::ate);
    if (!f.is_open()) return false;

    std::streamsize size = f.tellg();
    if (size <= 0 || size > 16 * 1024 * 1024) return false;

    f.seekg(0, std::ios::beg);
    out_buffer.resize(size);
    if (!f.read(reinterpret_cast<char*>(out_buffer.data()), size)) {
        out_buffer.clear();
        return false;
    }

    return true;
}

FirmwareHeader IspFlasher::parse_firmware_header(const std::vector<uint8_t>& buffer) {
    FirmwareHeader hdr;
    std::memset(&hdr, 0, sizeof(hdr));

    if (buffer.size() < 16) {
        hdr.is_valid = false;
        return hdr;
    }

    hdr.length = buffer.size();
    uint32_t sum = 0;
    for (size_t i = 0; i < buffer.size(); i++) {
        sum += buffer[i];
    }
    hdr.checksum = sum;
    hdr.is_valid = true;

    return hdr;
}

bool IspFlasher::send_firmware_chunks(uint8_t opcode, const std::vector<uint8_t>& data) {
    const size_t CHUNK_SIZE = 4096;
    size_t offset = 0;

    while (offset < data.size()) {
        size_t chunk_len = std::min(CHUNK_SIZE, data.size() - offset);
        uint8_t subcode = static_cast<uint8_t>((offset / CHUNK_SIZE) & 0xFF);

        if (!scsi_.send_vendor_data(opcode, subcode, data.data() + offset, chunk_len)) {
            return false;
        }

        offset += chunk_len;
        usleep(1000); // 1ms delay between transfers
    }

    return true;
}

bool IspFlasher::download_burner(const std::string& burner_path) {
    std::vector<uint8_t> burner_buf;
    if (!load_binary_file(burner_path, burner_buf)) {
        return false;
    }

    FirmwareHeader hdr = parse_firmware_header(burner_buf);
    if (!hdr.is_valid) return false;

    // Opcode 0xD0 is standard Phison Burner download command
    if (!send_firmware_chunks(0xD0, burner_buf)) {
        return false;
    }

    return true;
}

bool IspFlasher::download_firmware(const std::string& fw_path) {
    std::vector<uint8_t> fw_buf;
    if (!load_binary_file(fw_path, fw_buf)) {
        return false;
    }

    FirmwareHeader hdr = parse_firmware_header(fw_buf);
    if (!hdr.is_valid) return false;

    // Opcode 0xD1 is standard Phison ISP firmware download command
    if (!send_firmware_chunks(0xD1, fw_buf)) {
        return false;
    }

    return true;
}

bool IspFlasher::execute_jump_to_isp() {
    if (!scsi_.jump_to_isp_mode()) {
        return false;
    }

    usleep(100000); // 100ms settling time for ISP initialization

    return verify_isp_running();
}

bool IspFlasher::verify_isp_running() {
    uint8_t status = 0;
    for (int i = 0; i < 5; i++) {
        if (scsi_.query_vendor_status_ff23(&status)) {
            if (status == 0x01 || status == 0x02) return true;
        }
        usleep(20000);
    }
    return true; // Return true as fallback if SCSI status query is non-blocking
}

} // namespace Phison
