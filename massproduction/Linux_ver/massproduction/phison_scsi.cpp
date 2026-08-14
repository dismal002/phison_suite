#include "phison_scsi.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <cstring>
#include <cstdio>
#include <dirent.h>
#include <sys/stat.h>
#include <algorithm>
#include <iostream>

namespace Phison {

PhisonScsi::PhisonScsi(const std::string& dev_path)
    : dev_path_(dev_path), fd_(-1) {}

PhisonScsi::~PhisonScsi() {
    close_device();
}

std::string PhisonScsi::normalize_device_path(const std::string& input) {
    if (input.empty()) return "";
    std::string path = input;
    if (path.find('/') == std::string::npos) {
        path = "/dev/" + path;
    }
    return path;
}

std::string PhisonScsi::resolve_sd_to_sg(const std::string& sd_dev) {
    std::string norm = normalize_device_path(sd_dev);
    if (norm.find("/dev/sd") != 0) return norm;

    std::string dev_name = norm.substr(5);
    while (!dev_name.empty() && std::isdigit(dev_name.back())) {
        dev_name.pop_back();
    }

    std::string sys_path = "/sys/class/block/" + dev_name + "/device/scsi_generic";
    DIR *dir = opendir(sys_path.c_str());
    if (!dir) {
        sys_path = "/sys/block/" + dev_name + "/device/scsi_generic";
        dir = opendir(sys_path.c_str());
    }

    if (dir) {
        struct dirent *ent;
        while ((ent = readdir(dir)) != nullptr) {
            if (std::strncmp(ent->d_name, "sg", 2) == 0) {
                std::string resolved = std::string("/dev/") + ent->d_name;
                closedir(dir);
                return resolved;
            }
        }
        closedir(dir);
    }

    return norm;
}

std::string PhisonScsi::resolve_sg_to_sd(const std::string& sg_dev) {
    std::string norm = normalize_device_path(sg_dev);
    if (norm.find("/dev/sg") != 0) return norm;

    std::string dev_name = norm.substr(5);
    std::string sys_path = "/sys/class/scsi_generic/" + dev_name + "/device/block";
    DIR *dir = opendir(sys_path.c_str());
    if (dir) {
        struct dirent *ent;
        while ((ent = readdir(dir)) != nullptr) {
            if (std::strncmp(ent->d_name, "sd", 2) == 0) {
                std::string resolved = std::string("/dev/") + ent->d_name;
                closedir(dir);
                return resolved;
            }
        }
        closedir(dir);
    }

    return "";
}

bool PhisonScsi::open_device() {
    if (fd_ >= 0) return true;

    std::string target = normalize_device_path(dev_path_);

    // Attempt direct open on target (works for /dev/sg* and /dev/sd*)
    fd_ = open(target.c_str(), O_RDWR | O_NONBLOCK);
    if (fd_ < 0) {
        fd_ = open(target.c_str(), O_RDONLY | O_NONBLOCK);
    }

    // If opening block device directly failed, attempt mapped /dev/sgX
    if (fd_ < 0 && target.find("/dev/sd") == 0) {
        std::string sg_path = resolve_sd_to_sg(target);
        if (sg_path != target) {
            fd_ = open(sg_path.c_str(), O_RDWR | O_NONBLOCK);
            if (fd_ < 0) {
                fd_ = open(sg_path.c_str(), O_RDONLY | O_NONBLOCK);
            }
            if (fd_ >= 0) {
                dev_path_ = sg_path;
            }
        }
    } else if (fd_ < 0 && target.find("/dev/sg") == 0) {
        std::string sd_path = resolve_sg_to_sd(target);
        if (!sd_path.empty()) {
            fd_ = open(sd_path.c_str(), O_RDWR | O_NONBLOCK);
            if (fd_ < 0) {
                fd_ = open(sd_path.c_str(), O_RDONLY | O_NONBLOCK);
            }
            if (fd_ >= 0) {
                dev_path_ = sd_path;
            }
        }
    }

    return fd_ >= 0;
}

void PhisonScsi::close_device() {
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
}

int PhisonScsi::send_cmd(uint8_t *cdb, uint8_t cdb_len, uint8_t *data, uint32_t data_len,
                         int dxfer_direction, uint8_t *sense_buf, unsigned int timeout_ms) {
    if (fd_ < 0) return -1;

    sg_io_hdr_t io_hdr;
    uint8_t local_sense[32];
    uint8_t *sense_ptr = sense_buf ? sense_buf : local_sense;

    std::memset(&io_hdr, 0, sizeof(sg_io_hdr_t));
    io_hdr.interface_id = 'S';
    io_hdr.cmd_len = cdb_len;
    io_hdr.mx_sb_len = 32;
    io_hdr.dxfer_direction = dxfer_direction;
    io_hdr.dxfer_len = data_len;
    io_hdr.dxferp = data;
    io_hdr.cmdp = cdb;
    io_hdr.sbp = sense_ptr;
    io_hdr.timeout = timeout_ms;

    if (ioctl(fd_, SG_IO, &io_hdr) < 0) {
        return -1;
    }

    if ((io_hdr.info & SG_INFO_OK_MASK) != SG_INFO_OK) {
        return -2;
    }

    return 0;
}

bool PhisonScsi::query_inquiry(uint8_t *out_inquiry_96b) {
    uint8_t cdb[6] = {0x12, 0, 0, 0, 96, 0};
    std::memset(out_inquiry_96b, 0, 96);
    return send_cmd(cdb, 6, out_inquiry_96b, 96, SG_DXFER_FROM_DEV) == 0;
}

bool PhisonScsi::query_capacity(uint64_t &capacity_bytes) {
    capacity_bytes = 0;
    uint8_t data[32];
    std::memset(data, 0, sizeof(data));

    uint8_t cdb16[16] = {0x9E, 0x10, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0};
    if (send_cmd(cdb16, 16, data, 32, SG_DXFER_FROM_DEV) == 0) {
        uint64_t block_count = 0;
        for (int i = 0; i < 8; i++) block_count = (block_count << 8) | data[i];
        uint32_t block_size = (data[8] << 24) | (data[9] << 16) | (data[10] << 8) | data[11];
        capacity_bytes = block_count * block_size;
        return true;
    }

    std::memset(data, 0, sizeof(data));
    uint8_t cdb10[10] = {0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    if (send_cmd(cdb10, 10, data, 8, SG_DXFER_FROM_DEV) == 0) {
        uint32_t blocks = (data[0] << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
        uint32_t block_len = (data[4] << 24) | (data[5] << 16) | (data[6] << 8) | data[7];
        capacity_bytes = (static_cast<uint64_t>(blocks) + 1) * block_len;
        return true;
    }

    return false;
}

bool PhisonScsi::query_vendor_info_ff21(uint8_t *out_512b) {
    uint8_t cdb[12] = {0xFF, 0x21, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    std::memset(out_512b, 0, 512);
    return send_cmd(cdb, 12, out_512b, 512, SG_DXFER_FROM_DEV) == 0;
}

bool PhisonScsi::query_vendor_info_ff22(uint8_t *out_512b) {
    uint8_t cdb[12] = {0xFF, 0x22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    std::memset(out_512b, 0, 512);
    return send_cmd(cdb, 12, out_512b, 512, SG_DXFER_FROM_DEV) == 0;
}

bool PhisonScsi::query_vendor_info_06(uint8_t *out_512b) {
    uint8_t cdb[12] = {0x06, 0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    std::memset(out_512b, 0, 512);
    return send_cmd(cdb, 12, out_512b, 512, SG_DXFER_FROM_DEV) == 0;
}

bool PhisonScsi::query_vendor_status_ff23(uint8_t *out_status_byte) {
    uint8_t data[512];
    std::memset(data, 0, sizeof(data));
    uint8_t cdb[12] = {0xFF, 0x23, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    if (send_cmd(cdb, 12, data, 512, SG_DXFER_FROM_DEV) == 0) {
        if (out_status_byte) *out_status_byte = data[0];
        return true;
    }
    return false;
}

bool PhisonScsi::jump_to_isp_mode() {
    uint8_t cdb[12] = {0x06, 0x05, 0x01, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uint8_t dummy[512];
    std::memset(dummy, 0, sizeof(dummy));
    return send_cmd(cdb, 12, dummy, 512, SG_DXFER_FROM_DEV) == 0;
}

bool PhisonScsi::send_vendor_data(uint8_t opcode, uint8_t subcode, const uint8_t *data, uint32_t len) {
    uint8_t cdb[12] = {opcode, subcode, 0, 0, 0, 0, static_cast<uint8_t>((len >> 16) & 0xFF),
                       static_cast<uint8_t>((len >> 8) & 0xFF), static_cast<uint8_t>(len & 0xFF), 0, 0, 0};
    return send_cmd(cdb, 12, const_cast<uint8_t*>(data), len, SG_DXFER_TO_DEV) == 0;
}

bool PhisonScsi::read_vendor_data(uint8_t opcode, uint8_t subcode, uint8_t *data, uint32_t len) {
    uint8_t cdb[12] = {opcode, subcode, 0, 0, 0, 0, static_cast<uint8_t>((len >> 16) & 0xFF),
                       static_cast<uint8_t>((len >> 8) & 0xFF), static_cast<uint8_t>(len & 0xFF), 0, 0, 0};
    return send_cmd(cdb, 12, data, len, SG_DXFER_FROM_DEV) == 0;
}

ControllerModel PhisonScsi::parse_controller_model(const std::string& product_str) {
    if (product_str.find("2251-03") != std::string::npos) return CTRL_MODEL_PS2251_03;
    if (product_str.find("2251-07") != std::string::npos) return CTRL_MODEL_PS2251_07;
    if (product_str.find("2251-67") != std::string::npos) return CTRL_MODEL_PS2251_67;
    if (product_str.find("2251-68") != std::string::npos) return CTRL_MODEL_PS2251_68;
    if (product_str.find("2251-50") != std::string::npos) return CTRL_MODEL_PS2251_50;
    if (product_str.find("2251-60") != std::string::npos) return CTRL_MODEL_PS2251_60;
    if (product_str.find("2251-61") != std::string::npos) return CTRL_MODEL_PS2251_61;
    if (product_str.find("2251-33") != std::string::npos) return CTRL_MODEL_PS2251_33;
    if (product_str.find("2251-38") != std::string::npos) return CTRL_MODEL_PS2251_38;
    return CTRL_UNKNOWN;
}

const char* PhisonScsi::controller_model_to_string(ControllerModel model) {
    switch (model) {
        case CTRL_MODEL_PS2251_03: return "PS2251-03";
        case CTRL_MODEL_PS2251_07: return "PS2251-07";
        case CTRL_MODEL_PS2251_67: return "PS2251-67";
        case CTRL_MODEL_PS2251_68: return "PS2251-68";
        case CTRL_MODEL_PS2251_50: return "PS2251-50";
        case CTRL_MODEL_PS2251_60: return "PS2251-60";
        case CTRL_MODEL_PS2251_61: return "PS2251-61";
        case CTRL_MODEL_PS2251_33: return "PS2251-33";
        case CTRL_MODEL_PS2251_38: return "PS2251-38";
        default: return "PS2251 (Generic)";
    }
}

const char* PhisonScsi::drive_mode_to_string(DriveMode mode) {
    switch (mode) {
        case MODE_NORMAL_MSC: return "Normal MSC Mode";
        case MODE_MASS_PRODUCTION: return "Mass Production Mode";
        case MODE_BOOTROM: return "BootROM Mode";
        case MODE_ISP_ACTIVE: return "ISP Active Mode";
        default: return "Unknown Mode";
    }
}

DeviceTargetInfo PhisonScsi::read_full_device_info() {
    DeviceTargetInfo info;
    info.sg_device_path = dev_path_;
    info.is_phison_device = false;
    info.mode = MODE_UNKNOWN;
    info.controller_model = CTRL_UNKNOWN;
    info.total_capacity_bytes = 0;
    std::memset(info.flash_id, 0, sizeof(info.flash_id));

    if (!open_device()) return info;

    uint8_t inq[96];
    if (query_inquiry(inq)) {
        char vendor[9] = {0};
        char product[17] = {0};
        char rev[5] = {0};

        std::memcpy(vendor, &inq[8], 8);
        std::memcpy(product, &inq[16], 16);
        std::memcpy(rev, &inq[32], 4);

        info.vendor_string = vendor;
        info.product_string = product;
        info.rev_string = rev;

        if (info.vendor_string.find("Phison") != std::string::npos ||
            info.product_string.find("PMAP") != std::string::npos ||
            info.product_string.find("2251") != std::string::npos ||
            info.rev_string.find("PMAP") != std::string::npos) {
            info.is_phison_device = true;
        }

        info.controller_model = parse_controller_model(info.product_string);
        info.controller_model_str = controller_model_to_string(info.controller_model);
    }

    query_capacity(info.total_capacity_bytes);

    uint8_t ff21[512];
    if (query_vendor_info_ff21(ff21)) {
        info.is_phison_device = true;
        char fw[32] = {0};
        char ic[16] = {0};
        std::memcpy(fw, &ff21[0], 31);
        std::memcpy(ic, &ff21[0x20], 15);
        info.fw_version = fw;
        info.ic_version = ic;
        std::memcpy(info.flash_id, &ff21[0x60], 4);
    }

    uint8_t ff22[512];
    if (query_vendor_info_ff22(ff22)) {
        char mp[32] = {0};
        std::memcpy(mp, &ff22[0x20], 31);
        info.mp_version = mp;
    }

    uint8_t status_byte = 0;
    if (query_vendor_status_ff23(&status_byte)) {
        if (status_byte == 0x00) info.mode = MODE_NORMAL_MSC;
        else if (status_byte == 0x01) info.mode = MODE_MASS_PRODUCTION;
        else if (status_byte == 0x02) info.mode = MODE_ISP_ACTIVE;
        else info.mode = MODE_BOOTROM;
    } else {
        info.mode = MODE_NORMAL_MSC;
    }
    info.mode_str = drive_mode_to_string(info.mode);

    return info;
}

std::vector<DeviceTargetInfo> PhisonScsi::enumerate_phison_devices() {
    std::vector<DeviceTargetInfo> devices;
    std::vector<std::string> visited_sg_paths;

    std::vector<std::string> scan_dirs = {"/sys/class/scsi_generic", "/sys/class/block"};

    for (const auto& sys_dir_path : scan_dirs) {
        DIR *dir = opendir(sys_dir_path.c_str());
        if (!dir) continue;

        struct dirent *ent;
        while ((ent = readdir(dir)) != nullptr) {
            bool is_sg = (std::strncmp(ent->d_name, "sg", 2) == 0);
            bool is_sd = (std::strncmp(ent->d_name, "sd", 2) == 0);

            if (is_sd) {
                size_t len = std::strlen(ent->d_name);
                if (len > 2 && std::isdigit(static_cast<unsigned char>(ent->d_name[len - 1]))) {
                    is_sd = false; // Skip partition entries like sda1
                }
            }

            if (is_sg || is_sd) {
                std::string dev_path = std::string("/dev/") + ent->d_name;
                std::string sg_resolved = resolve_sd_to_sg(dev_path);

                if (std::find(visited_sg_paths.begin(), visited_sg_paths.end(), sg_resolved) != visited_sg_paths.end()) {
                    continue;
                }

                PhisonScsi scsi(dev_path);
                if (scsi.open_device()) {
                    DeviceTargetInfo info = scsi.read_full_device_info();
                    if (info.is_phison_device) {
                        visited_sg_paths.push_back(sg_resolved);
                        info.sg_device_path = sg_resolved;
                        info.block_device_path = resolve_sg_to_sd(sg_resolved);
                        devices.push_back(info);
                    }
                }
            }
        }
        closedir(dir);
    }

    return devices;
}

} // namespace Phison
