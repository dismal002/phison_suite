/**
 * @file mpall_types.h
 * @brief Common Types, SCSI Command Codes, and Controller Structures for Phison MPALL / STTOOL Linux Engine
 */

#ifndef MPALL_TYPES_H
#define MPALL_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Status & Error Codes
 * ========================================================================= */
typedef enum {
    MP_STATUS_SUCCESS            =  0,
    MP_STATUS_ERROR              = -1,
    MP_STATUS_INVALID_PARAM      = -2,
    MP_STATUS_DEVICE_NOT_FOUND   = -3,
    MP_STATUS_TIMEOUT            = -4,
    MP_STATUS_BAD_BLOCK          = -5,
    MP_STATUS_WRITE_PROTECT      = -6,
    MP_STATUS_ISP_FAIL           = -7,
    MP_STATUS_PREFORMAT_FAIL     = -8,
    MP_STATUS_INFOBLOCK_FAIL     = -9
} mp_status_t;

/* =========================================================================
 * Phison Vendor SCSI Opcodes & Sub-Commands
 * ========================================================================= */
#define PHISON_VENDOR_OPCODE_BASIC     0x06
#define PHISON_VENDOR_OPCODE_EXT       0xF1
#define PHISON_VENDOR_OPCODE_READ_PAGE 0xD0
#define PHISON_VENDOR_OPCODE_WRITE_PAGE 0xD2
#define PHISON_VENDOR_OPCODE_READ_BLK  0xD1
#define PHISON_VENDOR_OPCODE_WRITE_BLK 0xD3
#define PHISON_VENDOR_OPCODE_ERASE_BLK 0xD4

/* CNTCommand Sub-Opcodes */
#define ST_CMD_JUMP_BOOT_CODE          0xB306
#define ST_CMD_DIRECT_PAGE_READ        0xD006
#define ST_CMD_DIRECT_PAGE_WRITE       0xD206
#define ST_CMD_DIRECT_BLOCK_READ       0xD106
#define ST_CMD_DIRECT_BLOCK_WRITE      0xD306
#define ST_CMD_DIRECT_BLOCK_ERASE      0xD406
#define ST_CMD_SET_FEATURE             0xDB06
#define ST_CMD_DUMP_SRAM               0xE106
#define ST_CMD_WRITE_SRAM              0xE206
#define ST_CMD_GET_SET_RETRY_TABLE     0xE606
#define ST_CMD_MARK_BAD                0xE806
#define ST_CMD_FW_SORTING              0x30C4

/* =========================================================================
 * SCSI Transport Structures
 * ========================================================================= */
#pragma pack(push, 1)

typedef struct {
    uint8_t cdb[16];
    uint8_t cdb_len;
    void   *data_buf;
    uint32_t data_len;
    uint8_t  direction; /* 0 = none, 1 = read (device-to-host), 2 = write (host-to-device) */
    uint32_t timeout_ms;
} mp_scsi_cmd_t;

/* =========================================================================
 * Controller & Flashing Data Structures
 * ========================================================================= */
typedef struct {
    uint16_t controller_type;    /* e.g., 0x2251 (PS2251-07 / PS2251-67) */
    uint8_t  ic_ver;
    uint8_t  flash_type;
    uint8_t  channel_count;
    uint8_t  ce_count;
    uint32_t total_blocks;
    uint32_t page_per_block;
    uint32_t sector_per_page;
    uint32_t spare_blocks;
    uint8_t  vid[4];
    uint8_t  pid[4];
    char     vendor_string[9];
    char     product_string[17];
    char     revision_string[5];
} mp_device_info_t;

typedef struct {
    uint8_t  mode;              /* 0 = Normal, 1 = Low Level, 2 = High Level */
    uint8_t  erase_good_block;
    uint8_t  ecc_setting;
    uint32_t reserve_block_count;
    uint32_t bad_block_threshold;
    uint8_t  enable_sorting;
    uint8_t  fw_sorting_level;
} mp_preformat_param_t;

typedef struct {
    uint32_t block_index;
    uint32_t page_index;
    uint32_t sector_offset;
    uint8_t  mode_flags;
    uint32_t data_bytes;
    uint8_t  buffer[4096];
} mp_infoblock_param_t;

typedef struct {
    uint8_t  retry_count;
    uint8_t  retry_table[64];
    uint16_t status_flags;
} mp_retry_table_t;

typedef struct {
    uint8_t  fat_type;         /* 12 = FAT12, 16 = FAT16, 32 = FAT32 */
    uint32_t total_sectors;
    uint32_t cluster_size;
    uint32_t alignment_sector;
    uint32_t reserved_sectors;
    char     volume_label[11];
} mp_fat_param_t;

typedef struct {
    uint32_t security_area_size;
    uint8_t  password_hash[32];
    uint8_t  enable_hidden_zone;
    uint32_t hidden_zone_lba;
} mp_security_param_t;

#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif /* MPALL_TYPES_H */
