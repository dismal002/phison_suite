#ifndef PHISON_GETINFO_H
#define PHISON_GETINFO_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <scsi/sg.h>
#include <scsi/scsi.h>
#include <stdint.h>
#include <dirent.h>
#include <ctype.h>
#include <limits.h>
#include <stdbool.h>

#define PHISON_VENDOR_ID "Phison  "
#define SG_TIMEOUT 5000
#define SENSE_BUFFER_SIZE 255

typedef enum {
    PS_MODE_UNKNOWN,
    PS_MODE_NORMAL,
    PS_MODE_MP,
    PS_MODE_BOOTROM,
    PS_MODE_HBRBOOT,
    PS_MODE_HID
} PhisonDriveMode;

typedef enum {
    PS_CONTROLLER_UNKNOWN,
    PS2251_03,
    PS2251_07,
    PS2251_09,
    PS2251_68,
    PS2241_01,
    PS2240_01
} PhisonControllerModel;

typedef struct {
    char fw_version[32];
    char fw_version_info[64];
    char fw_sub_version[16];
    char ic_version[32];
    char mp_version[32];
    char controller_model[32];
    uint8_t flash_id[4];
    char flash_type[64];
    char serial_number[32];
    uint16_t vendor_id;
    uint16_t product_id;
    char usb_manufacturer[256];
    char usb_product[256];
    uint64_t total_capacity;
    uint64_t lun0_capacity;
    uint64_t lun1_capacity;
    uint32_t hidden_area_size;
    uint8_t wear_level;
    uint8_t copy_back_enabled;
    uint8_t cache_read_enabled;
    uint8_t cache_write_enabled;
} PhisonDeviceInfo;

typedef struct {
    uint8_t response_code;
    uint8_t sense_key;
    uint8_t asc;
    uint8_t ascq;
    char message[256];
} ScsiSenseData;

typedef enum {
    CMD_INQUIRY,
    CMD_READ_CAPACITY_10,
    CMD_READ_CAPACITY_16,
    CMD_VENDOR_16_INFO,
    CMD_VENDOR_FE_INFO,
    CMD_GET_INFO_06,
    CMD_GET_INFO_FF21,
    CMD_GET_INFO_FF22,
    CMD_GET_STATUS_FF23,
    CMD_MAX
} PhisonCmdID;

typedef struct {
    uint8_t cdb[16];
    uint8_t cdb_len;
    uint32_t data_len;
    int dxfer_dir;
    const char *name;
    const char *description;
} PhisonCommandDef;

typedef struct {
    uint16_t fw_version_offset;
    uint16_t ic_version_offset;
    uint16_t serial_offset;
    uint16_t flash_id_offset;
} ControllerParsingMap;

void decode_scsi_sense(const uint8_t *sense_buffer, size_t len, ScsiSenseData *decoded);
void print_scsi_sense_error(const uint8_t *sense_buffer, size_t len);
int send_scsi_command_with_sense(int fd, uint8_t *cdb, uint8_t cdb_len, uint8_t *data,
                                uint32_t data_len, int dxfer_direction, uint8_t *sense_buf);
int send_scsi_command(int fd, uint8_t *cdb, uint8_t cdb_len, uint8_t *data,
                     uint32_t data_len, int dxfer_direction);
int execute_phison_cmd(int fd, PhisonCmdID cmd_id, uint8_t *out_data);

PhisonControllerModel detect_controller_model(const uint8_t *inquiry_data);
const char *controller_model_str(PhisonControllerModel model);
ControllerParsingMap get_parsing_offsets(PhisonControllerModel model);
PhisonDriveMode detect_drive_mode(int fd, const uint8_t *inquiry_data, uint16_t product_id);
const char *drive_mode_str(PhisonDriveMode mode);

int get_sg_device_usb_info(const char *sg_dev_name, PhisonDeviceInfo *info);
void parse_capacity(int fd, PhisonDeviceInfo *info);
void parse_vendor_info(int fd, const uint8_t *inquiry_data, PhisonDeviceInfo *info);
void parse_inquiry_response(const uint8_t *inquiry_data, PhisonDeviceInfo *info);
void print_hex_dump(const char *label, const uint8_t *data, size_t len);
void format_capacity(uint64_t bytes, char *buf, size_t buflen);
void print_phison_device_info(int fd, const char *dev_path, const uint8_t *inquiry_data);
void print_phison_info(const char *dev_path);
int open_phison_device(const char *input_path, char *out_path, size_t out_len);

#endif
