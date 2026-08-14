#include "phison_getinfo.h"

static const PhisonCommandDef COMMAND_TABLE[CMD_MAX] = {
    [CMD_INQUIRY] = {
        {INQUIRY, 0, 0, 0, 96, 0}, 6, 96, SG_DXFER_FROM_DEV,
        "INQUIRY", "Standard SCSI Inquiry"
    },
    [CMD_READ_CAPACITY_10] = {
        {0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 10, 8, SG_DXFER_FROM_DEV,
        "READ CAPACITY (10)", "Read 10-byte capacity"
    },
    [CMD_READ_CAPACITY_16] = {
        {0x9E, 0x10, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0}, 16, 32, SG_DXFER_FROM_DEV,
        "READ CAPACITY (16)", "Read 16-byte capacity for large drives"
    },
    [CMD_VENDOR_16_INFO] = {
        {0x16, 0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 12, 512, SG_DXFER_FROM_DEV,
        "VENDOR 0x16 INFO", "Phison vendor query 0x16"
    },
    [CMD_VENDOR_FE_INFO] = {
        {0xFE, 0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 12, 512, SG_DXFER_FROM_DEV,
        "VENDOR 0xFE INFO", "Phison controller variant 0xFE"
    },
    [CMD_GET_INFO_06] = {
        {0x06, 0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 12, 512, SG_DXFER_FROM_DEV,
        "VENDOR GET INFO (0x06)", "Vendor specific info command 0x06"
    },
    [CMD_GET_INFO_FF21] = {
        {0xFF, 0x21, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 12, 512, SG_DXFER_FROM_DEV,
        "VENDOR GET INFO (0xFF 0x21)", "Vendor specific info 0xFF/0x21"
    },
    [CMD_GET_INFO_FF22] = {
        {0xFF, 0x22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 12, 512, SG_DXFER_FROM_DEV,
        "VENDOR GET INFO (0xFF 0x22)", "Extended firmware information"
    },
    [CMD_GET_STATUS_FF23] = {
        {0xFF, 0x23, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 12, 512, SG_DXFER_FROM_DEV,
        "VENDOR STATUS (0xFF 0x23)", "Device status query"
    }
};

void decode_scsi_sense(const uint8_t *sense_buffer, size_t len, ScsiSenseData *decoded) {
    memset(decoded, 0, sizeof(*decoded));

    if (len < 3) {
        snprintf(decoded->message, sizeof(decoded->message), "Invalid sense buffer (too short)");
        return;
    }

    decoded->response_code = sense_buffer[0] & 0x7F;
    decoded->sense_key = sense_buffer[2] & 0x0F;

    if (len >= 13) {
        decoded->asc = sense_buffer[12];
        decoded->ascq = sense_buffer[13];
    }

    const char *sense_key_str = "";
    switch (decoded->sense_key) {
        case 0x00: sense_key_str = "NO SENSE"; break;
        case 0x01: sense_key_str = "RECOVERED ERROR"; break;
        case 0x02: sense_key_str = "NOT READY"; break;
        case 0x03: sense_key_str = "MEDIUM ERROR"; break;
        case 0x04: sense_key_str = "HARDWARE ERROR"; break;
        case 0x05: sense_key_str = "ILLEGAL REQUEST"; break;
        case 0x06: sense_key_str = "UNIT ATTENTION"; break;
        case 0x07: sense_key_str = "DATA PROTECT"; break;
        case 0x08: sense_key_str = "BLANK CHECK"; break;
        case 0x0B: sense_key_str = "ABORTED COMMAND"; break;
        case 0x0D: sense_key_str = "VOLUME OVERFLOW"; break;
        case 0x0E: sense_key_str = "MISCOMPARE"; break;
        default: sense_key_str = "UNKNOWN"; break;
    }

    snprintf(decoded->message, sizeof(decoded->message),
             "Sense: %s (Key=0x%02X, ASC=0x%02X, ASCQ=0x%02X)",
             sense_key_str, decoded->sense_key, decoded->asc, decoded->ascq);
}

void print_scsi_sense_error(const uint8_t *sense_buffer, size_t len) {
    ScsiSenseData decoded;
    decode_scsi_sense(sense_buffer, len, &decoded);
    printf("  [-] SCSI Error: %s\n", decoded.message);
}

int send_scsi_command_with_sense(int fd, uint8_t *cdb, uint8_t cdb_len, uint8_t *data,
                                uint32_t data_len, int dxfer_direction, uint8_t *sense_buf) {
    sg_io_hdr_t io_hdr;
    uint8_t local_sense[SENSE_BUFFER_SIZE];
    uint8_t *sense_ptr = sense_buf ? sense_buf : local_sense;

    memset(&io_hdr, 0, sizeof(sg_io_hdr_t));
    io_hdr.interface_id = 'S';
    io_hdr.cmd_len = cdb_len;
    io_hdr.mx_sb_len = SENSE_BUFFER_SIZE;
    io_hdr.dxfer_direction = dxfer_direction;
    io_hdr.dxfer_len = data_len;
    io_hdr.dxferp = data;
    io_hdr.cmdp = cdb;
    io_hdr.sbp = sense_ptr;
    io_hdr.timeout = SG_TIMEOUT;

    if (ioctl(fd, SG_IO, &io_hdr) < 0) {
        perror("SG_IO ioctl error");
        return -1;
    }

    if ((io_hdr.info & SG_INFO_OK_MASK) != SG_INFO_OK) {
        if (io_hdr.sb_len_wr > 0) {
            print_scsi_sense_error(sense_ptr, io_hdr.sb_len_wr);
        }
        return -2;
    }

    return 0;
}

int send_scsi_command(int fd, uint8_t *cdb, uint8_t cdb_len, uint8_t *data,
                     uint32_t data_len, int dxfer_direction) {
    return send_scsi_command_with_sense(fd, cdb, cdb_len, data, data_len, dxfer_direction, NULL);
}

int execute_phison_cmd(int fd, PhisonCmdID cmd_id, uint8_t *out_data) {
    if (cmd_id >= CMD_MAX) return -1;

    const PhisonCommandDef *cmd = &COMMAND_TABLE[cmd_id];
    uint8_t cdb_copy[16];
    memcpy(cdb_copy, cmd->cdb, cmd->cdb_len);

    return send_scsi_command(fd, cdb_copy, cmd->cdb_len, out_data, cmd->data_len, cmd->dxfer_dir);
}

PhisonControllerModel detect_controller_model(const uint8_t *inquiry_data) {
    if (inquiry_data == NULL) return PS_CONTROLLER_UNKNOWN;

    const uint8_t *product_ptr = &inquiry_data[16];
    char product_str[32];
    snprintf(product_str, sizeof(product_str), "%.16s", (const char *)product_ptr);

    if (strstr(product_str, "2251-03")) return PS2251_03;
    if (strstr(product_str, "2251-07")) return PS2251_07;
    if (strstr(product_str, "2251-09")) return PS2251_09;
    if (strstr(product_str, "2251-68")) return PS2251_68;
    if (strstr(product_str, "2241-01") || strstr(product_str, "PS2241")) return PS2241_01;
    if (strstr(product_str, "2240-01") || strstr(product_str, "PS2240")) return PS2240_01;

    return PS_CONTROLLER_UNKNOWN;
}

const char *controller_model_str(PhisonControllerModel model) {
    switch (model) {
        case PS2251_03: return "PS2251-03";
        case PS2251_07: return "PS2251-07";
        case PS2251_09: return "PS2251-09";
        case PS2251_68: return "PS2251-68";
        case PS2241_01: return "PS2241-01";
        case PS2240_01: return "PS2240-01";
        default: return "UNKNOWN";
    }
}

ControllerParsingMap get_parsing_offsets(PhisonControllerModel model) {
    ControllerParsingMap map = {0};

    switch (model) {
        case PS2251_03:
        case PS2251_07:
            map.fw_version_offset = 0x00;
            map.ic_version_offset = 0x20;
            map.serial_offset = 0x40;
            map.flash_id_offset = 0x60;
            break;
        case PS2251_09:
        case PS2251_68:
        case PS2241_01:
            map.fw_version_offset = 0x08;
            map.ic_version_offset = 0x28;
            map.serial_offset = 0x48;
            map.flash_id_offset = 0x68;
            break;
        default:
            map.fw_version_offset = 0x00;
            map.ic_version_offset = 0x20;
            map.serial_offset = 0x40;
            map.flash_id_offset = 0x60;
            break;
    }

    return map;
}

PhisonDriveMode detect_drive_mode(int fd, const uint8_t *inquiry_data, uint16_t product_id) {
    if (inquiry_data == NULL) return PS_MODE_UNKNOWN;

    uint8_t device_type = inquiry_data[0] & 0x1F;

    if (product_id >= 0xD900 && product_id <= 0xDAFF) {
        return PS_MODE_BOOTROM;
    }

    if (device_type == 0) {
        uint8_t test_buf[512];
        memset(test_buf, 0, sizeof(test_buf));

        uint8_t cdb[12] = {0xFF, 0x23, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        if (send_scsi_command(fd, cdb, 12, test_buf, 512, SG_DXFER_FROM_DEV) == 0) {
            if (test_buf[0] == 0x00) return PS_MODE_NORMAL;
            if (test_buf[0] == 0x01) return PS_MODE_MP;
        }

        return PS_MODE_NORMAL;
    }

    return PS_MODE_UNKNOWN;
}

const char *drive_mode_str(PhisonDriveMode mode) {
    switch (mode) {
        case PS_MODE_NORMAL: return "Normal Mode (MSC)";
        case PS_MODE_MP: return "Mass Production Mode";
        case PS_MODE_BOOTROM: return "BootROM Mode";
        case PS_MODE_HBRBOOT: return "HID BootROM Mode";
        case PS_MODE_HID: return "HID Mode";
        default: return "Unknown Mode";
    }
}

void parse_capacity(int fd, PhisonDeviceInfo *info) {
    uint8_t data_buf[32];

    memset(data_buf, 0, sizeof(data_buf));
    if (execute_phison_cmd(fd, CMD_READ_CAPACITY_16, data_buf) == 0) {
        uint64_t block_count = 0;
        for (int i = 0; i < 8; i++) {
            block_count = (block_count << 8) | data_buf[i];
        }
        uint32_t block_size = (data_buf[8] << 24) | (data_buf[9] << 16) |
                             (data_buf[10] << 8) | data_buf[11];
        info->total_capacity = block_count * block_size;
    } else {
        memset(data_buf, 0, sizeof(data_buf));
        if (execute_phison_cmd(fd, CMD_READ_CAPACITY_10, data_buf) == 0) {
            uint32_t blocks = (data_buf[0] << 24) | (data_buf[1] << 16) |
                            (data_buf[2] << 8) | data_buf[3];
            uint32_t block_len = (data_buf[4] << 24) | (data_buf[5] << 16) |
                               (data_buf[6] << 8) | data_buf[7];
            info->total_capacity = ((uint64_t)blocks + 1) * block_len;
        }
    }

    /* TODO: LUN 0/1 capacities require vendor-specific Phison query commands not yet implemented.
     * Until those are available, keep info->lun0_capacity and info->lun1_capacity at zero. */
}

void parse_vendor_info(int fd, const uint8_t *inquiry_data, PhisonDeviceInfo *info) {
    uint8_t data_buf[512];
    PhisonControllerModel model = detect_controller_model(inquiry_data);
    ControllerParsingMap offsets = get_parsing_offsets(model);

    memset(data_buf, 0, sizeof(data_buf));
    int result = execute_phison_cmd(fd, CMD_GET_INFO_FF21, data_buf);
    if (result == 0) {
        if ((int)(offsets.fw_version_offset + 31) < (int)sizeof(data_buf)) {
            snprintf(info->fw_version, sizeof(info->fw_version), "%.31s",
                    (const char *)&data_buf[offsets.fw_version_offset]);
        }

        if ((int)(offsets.ic_version_offset + 15) < (int)sizeof(data_buf)) {
            snprintf(info->ic_version, sizeof(info->ic_version), "%.15s",
                    (const char *)&data_buf[offsets.ic_version_offset]);
        }

        if ((int)(offsets.flash_id_offset + 3) < (int)sizeof(data_buf)) {
            for (int i = 0; i < 4; i++) {
                info->flash_id[i] = data_buf[offsets.flash_id_offset + i];
            }
        }
    }

    memset(data_buf, 0, sizeof(data_buf));
    if (execute_phison_cmd(fd, CMD_GET_INFO_FF22, data_buf) == 0) {
        if ((0x20 + 64) <= sizeof(data_buf)) {
            snprintf(info->fw_version_info, sizeof(info->fw_version_info), "%.63s",
                    (const char *)&data_buf[0x20]);
        }
    }

    memset(data_buf, 0, sizeof(data_buf));
    if (execute_phison_cmd(fd, CMD_GET_INFO_06, data_buf) == 0) {
        if ((0x18 + 32) <= sizeof(data_buf)) {
            snprintf(info->mp_version, sizeof(info->mp_version), "%.31s",
                    (const char *)&data_buf[0x18]);
        }
    }
}

void parse_inquiry_response(const uint8_t *inquiry_data, PhisonDeviceInfo *info) {
    if (inquiry_data == NULL) return;
    snprintf(info->controller_model, sizeof(info->controller_model), "%s",
            controller_model_str(detect_controller_model(inquiry_data)));
}

void print_hex_dump(const char *label, const uint8_t *data, size_t len) {
    printf("%s:\n", label);
    for (size_t i = 0; i < len; i += 16) {
        printf("  %04zx  ", i);
        for (size_t j = 0; j < 16; j++) {
            if (i + j < len)
                printf("%02x ", data[i + j]);
            else
                printf("   ");
        }
        printf(" |");
        for (size_t j = 0; j < 16; j++) {
            if (i + j < len) {
                unsigned char c = data[i + j];
                printf("%c", isprint(c) ? c : '.');
            } else {
                printf(" ");
            }
        }
        printf("|\n");
    }
}

void format_capacity(uint64_t bytes, char *buf, size_t buflen) {
    const char *units[] = {"B", "KB", "MB", "GB", "TB"};
    double size = (double)bytes;
    int unit_idx = 0;

    while (size >= 1024.0 && unit_idx < (int)sizeof(units) - 1) {
        size /= 1024.0;
        unit_idx++;
    }

    snprintf(buf, buflen, "%.2f %s", size, units[unit_idx]);
}

void print_phison_device_info(int fd, const char *dev_path, const uint8_t *inquiry_data) {
    PhisonDeviceInfo info;
    memset(&info, 0, sizeof(info));

    char vendor[9], product[17], rev[5];
    snprintf(vendor, sizeof(vendor), "%.8s", (const char *)&inquiry_data[8]);
    snprintf(product, sizeof(product), "%.16s", (const char *)&inquiry_data[16]);
    snprintf(rev, sizeof(rev), "%.4s", (const char *)&inquiry_data[32]);

    printf("\n════════════════════════════════════════════════════════════\n");
    printf("Found Phison Device: %s\n", dev_path);
    printf("════════════════════════════════════════════════════════════\n");

    printf("[INQUIRY]\n");
    printf("  Vendor:           %s\n", vendor);
    printf("  Product:          %s\n", product);
    printf("  Revision:         %s\n", rev);

    PhisonControllerModel model = detect_controller_model(inquiry_data);

    if (get_sg_device_usb_info(dev_path, &info) != 0) {
        info.vendor_id = 0;
        info.product_id = 0;
        snprintf(info.usb_manufacturer, sizeof(info.usb_manufacturer), "%s", "N/A");
        snprintf(info.usb_product, sizeof(info.usb_product), "%s", "N/A");
    }

    PhisonDriveMode mode = detect_drive_mode(fd, inquiry_data, info.product_id);

    printf("\n[CONTROLLER]\n");
    printf("  Model:            %s\n", controller_model_str(model));
    printf("  Drive Mode:       %s\n", drive_mode_str(mode));

    printf("\n[USB DESCRIPTORS]\n");
    printf("  VID:PID:          0x%04X:0x%04X\n", info.vendor_id, info.product_id);
    printf("  Manufacturer:     %s\n", info.usb_manufacturer);
    printf("  Product:          %s\n", info.usb_product);
    if (strlen(info.serial_number) > 0) {
        printf("  Serial Number:    %s\n", info.serial_number);
    } else {
        printf("  Serial Number:    N/A\n");
    }

    parse_inquiry_response(inquiry_data, &info);
    parse_capacity(fd, &info);
    parse_vendor_info(fd, inquiry_data, &info);

    printf("\n[CAPACITY]\n");
    char cap_str[32];
    if (info.total_capacity > 0) {
        format_capacity(info.total_capacity, cap_str, sizeof(cap_str));
        printf("  Total:            %s\n", cap_str);
        if (info.lun0_capacity > 0) {
            format_capacity(info.lun0_capacity, cap_str, sizeof(cap_str));
            printf("  LUN 0:            %s\n", cap_str);
        }
        if (info.lun1_capacity > 0) {
            format_capacity(info.lun1_capacity, cap_str, sizeof(cap_str));
            printf("  LUN 1:            %s\n", cap_str);
        }
    } else {
        printf("  Total:            N/A (could not read capacity)\n");
    }

    printf("\n[FIRMWARE]\n");
    if (strlen(info.fw_version) > 0) {
        printf("  Version:          %s\n", info.fw_version);
    } else {
        printf("  Version:          N/A\n");
    }
    if (strlen(info.fw_version_info) > 0) {
        printf("  Version Info:     %s\n", info.fw_version_info);
    }
    if (strlen(info.fw_sub_version) > 0) {
        printf("  Sub-version:      %s\n", info.fw_sub_version);
    }
    if (strlen(info.mp_version) > 0) {
        printf("  MP Version:       %s\n", info.mp_version);
    }

    printf("\n[IC & FLASH]\n");
    if (strlen(info.ic_version) > 0) {
        printf("  IC Version:       %s\n", info.ic_version);
    } else {
        printf("  IC Version:       N/A\n");
    }
    if (info.flash_id[0] != 0) {
        printf("  Flash ID:         0x%02X 0x%02X 0x%02X 0x%02X\n",
               info.flash_id[0], info.flash_id[1], info.flash_id[2], info.flash_id[3]);
    } else {
        printf("  Flash ID:         N/A\n");
    }

    printf("\n════════════════════════════════════════════════════════════\n");
}

int open_phison_device(const char *input_path, char *out_path, size_t out_len) {
    char target[512];
    if (input_path[0] != '/') {
        snprintf(target, sizeof(target), "/dev/%s", input_path);
    } else {
        snprintf(target, sizeof(target), "%s", input_path);
    }

    int fd = open(target, O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        fd = open(target, O_RDONLY | O_NONBLOCK);
    }

    if (fd >= 0) {
        if (out_path) snprintf(out_path, out_len, "%s", target);
        return fd;
    }

    const char *dev_basename = strrchr(target, '/');
    dev_basename = dev_basename ? dev_basename + 1 : target;

    if (strncmp(dev_basename, "sd", 2) == 0) {
        char dev_clean[64];
        snprintf(dev_clean, sizeof(dev_clean), "%s", dev_basename);
        size_t len = strlen(dev_clean);
        while (len > 0 && dev_clean[len - 1] >= '0' && dev_clean[len - 1] <= '9') {
            dev_clean[--len] = '\0';
        }

        char sys_path[512];
        snprintf(sys_path, sizeof(sys_path), "/sys/class/block/%s/device/scsi_generic", dev_clean);
        DIR *dir = opendir(sys_path);
        if (!dir) {
            snprintf(sys_path, sizeof(sys_path), "/sys/block/%s/device/scsi_generic", dev_clean);
            dir = opendir(sys_path);
        }

        if (dir) {
            struct dirent *ent;
            while ((ent = readdir(dir)) != NULL) {
                if (strncmp(ent->d_name, "sg", 2) == 0) {
                    char sg_path[512];
                    snprintf(sg_path, sizeof(sg_path), "/dev/%s", ent->d_name);
                    fd = open(sg_path, O_RDWR | O_NONBLOCK);
                    if (fd < 0) fd = open(sg_path, O_RDONLY | O_NONBLOCK);
                    if (fd >= 0) {
                        if (out_path) snprintf(out_path, out_len, "%s", sg_path);
                        closedir(dir);
                        return fd;
                    }
                }
            }
            closedir(dir);
        }
    } else if (strncmp(dev_basename, "sg", 2) == 0) {
        char sys_path[512];
        snprintf(sys_path, sizeof(sys_path), "/sys/class/scsi_generic/%s/device/block", dev_basename);
        DIR *dir = opendir(sys_path);
        if (dir) {
            struct dirent *ent;
            while ((ent = readdir(dir)) != NULL) {
                if (strncmp(ent->d_name, "sd", 2) == 0) {
                    char sd_path[512];
                    snprintf(sd_path, sizeof(sd_path), "/dev/%s", ent->d_name);
                    fd = open(sd_path, O_RDWR | O_NONBLOCK);
                    if (fd < 0) fd = open(sd_path, O_RDONLY | O_NONBLOCK);
                    if (fd >= 0) {
                        if (out_path) snprintf(out_path, out_len, "%s", sd_path);
                        closedir(dir);
                        return fd;
                    }
                }
            }
            closedir(dir);
        }
    }

    if (out_path) snprintf(out_path, out_len, "%s", target);
    return -1;
}

void print_phison_info(const char *dev_path) {
    char actual_path[512];
    int fd = open_phison_device(dev_path, actual_path, sizeof(actual_path));
    if (fd < 0) {
        return;
    }

    uint8_t data_buf[512];
    memset(data_buf, 0, sizeof(data_buf));
    if (execute_phison_cmd(fd, CMD_INQUIRY, data_buf) == 0) {
        char vendor[9];
        snprintf(vendor, sizeof(vendor), "%.8s", (const char *)&data_buf[8]);

        if (strncmp(vendor, PHISON_VENDOR_ID, 8) == 0 ||
            strstr(vendor, "Phison") != NULL || strstr(vendor, "USB") != NULL) {
            print_phison_device_info(fd, actual_path, data_buf);
        }
    }

    close(fd);
}
