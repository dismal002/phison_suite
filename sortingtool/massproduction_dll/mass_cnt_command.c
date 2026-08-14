/**
 * @file mass_cnt_command.c
 * @brief Implementation of Vendor SCSI Pass-Through Commands for Phison Controllers on Linux
 */

#include "mass_cnt_command.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <scsi/sg.h>
#include <errno.h>

mass_status_t mass_scsi_send_command(int fd, mass_scsi_cmd_t *cmd)
{
    if (fd < 0 || !cmd) {
        return MASS_STATUS_INVALID_PARAM;
    }

    sg_io_hdr_t io_hdr;
    uint8_t sense_buffer[32];

    memset(&io_hdr, 0, sizeof(sg_io_hdr_t));
    memset(sense_buffer, 0, sizeof(sense_buffer));

    io_hdr.interface_id = 'S';
    io_hdr.cmd_len = cmd->cdb_len ? cmd->cdb_len : 16;
    io_hdr.cmdp = cmd->cdb;
    io_hdr.dxferp = cmd->data_buf;
    io_hdr.dxfer_len = cmd->data_len;
    io_hdr.sbp = sense_buffer;
    io_hdr.mx_sb_len = sizeof(sense_buffer);
    io_hdr.timeout = cmd->timeout_ms ? cmd->timeout_ms : 5000;

    switch (cmd->direction) {
        case 1:
            io_hdr.dxfer_direction = SG_DXFER_FROM_DEV;
            break;
        case 2:
            io_hdr.dxfer_direction = SG_DXFER_TO_DEV;
            break;
        default:
            io_hdr.dxfer_direction = SG_DXFER_NONE;
            break;
    }

    if (ioctl(fd, SG_IO, &io_hdr) < 0) {
        return MASS_STATUS_ERROR;
    }

    if ((io_hdr.info & SG_INFO_OK_MASK) != SG_INFO_OK || io_hdr.status != 0) {
        return MASS_STATUS_ERROR;
    }

    return MASS_STATUS_SUCCESS;
}

mass_status_t sort_jump_boot_code(int fd, uint8_t boot_mode)
{
    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_BASIC;
    cmd.cdb[1] = boot_mode;
    cmd.cdb[4] = (uint8_t)(MASS_CMD_JUMP_BOOT_CODE >> 8);
    cmd.cdb[5] = (uint8_t)(MASS_CMD_JUMP_BOOT_CODE & 0xFF);
    cmd.cdb_len = 16;
    cmd.direction = 0;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_direct_page_write(int fd, uint32_t block_idx, uint32_t page_idx, const uint8_t *data, uint32_t length)
{
    if (!data || length == 0) return MASS_STATUS_INVALID_PARAM;

    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_WRITE_PAGE;
    cmd.cdb[2] = (uint8_t)((block_idx >> 24) & 0xFF);
    cmd.cdb[3] = (uint8_t)((block_idx >> 16) & 0xFF);
    cmd.cdb[4] = (uint8_t)((block_idx >> 8) & 0xFF);
    cmd.cdb[5] = (uint8_t)(block_idx & 0xFF);
    cmd.cdb[6] = (uint8_t)((page_idx >> 8) & 0xFF);
    cmd.cdb[7] = (uint8_t)(page_idx & 0xFF);

    cmd.cdb_len = 16;
    cmd.data_buf = (void *)data;
    cmd.data_len = length;
    cmd.direction = 2; /* Host to device */

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_direct_page_read(int fd, uint32_t block_idx, uint32_t page_idx, uint8_t *data, uint32_t length)
{
    if (!data || length == 0) return MASS_STATUS_INVALID_PARAM;

    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_READ_PAGE;
    cmd.cdb[2] = (uint8_t)((block_idx >> 24) & 0xFF);
    cmd.cdb[3] = (uint8_t)((block_idx >> 16) & 0xFF);
    cmd.cdb[4] = (uint8_t)((block_idx >> 8) & 0xFF);
    cmd.cdb[5] = (uint8_t)(block_idx & 0xFF);
    cmd.cdb[6] = (uint8_t)((page_idx >> 8) & 0xFF);
    cmd.cdb[7] = (uint8_t)(page_idx & 0xFF);

    cmd.cdb_len = 16;
    cmd.data_buf = data;
    cmd.data_len = length;
    cmd.direction = 1; /* Device to host */

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_direct_one_block_write(int fd, uint32_t block_idx, const uint8_t *data, uint32_t length)
{
    if (!data || length == 0) return MASS_STATUS_INVALID_PARAM;

    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_WRITE_BLK;
    cmd.cdb[2] = (uint8_t)((block_idx >> 24) & 0xFF);
    cmd.cdb[3] = (uint8_t)((block_idx >> 16) & 0xFF);
    cmd.cdb[4] = (uint8_t)((block_idx >> 8) & 0xFF);
    cmd.cdb[5] = (uint8_t)(block_idx & 0xFF);

    cmd.cdb_len = 16;
    cmd.data_buf = (void *)data;
    cmd.data_len = length;
    cmd.direction = 2;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_direct_one_block_read(int fd, uint32_t block_idx, uint8_t *data, uint32_t length)
{
    if (!data || length == 0) return MASS_STATUS_INVALID_PARAM;

    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_READ_BLK;
    cmd.cdb[2] = (uint8_t)((block_idx >> 24) & 0xFF);
    cmd.cdb[3] = (uint8_t)((block_idx >> 16) & 0xFF);
    cmd.cdb[4] = (uint8_t)((block_idx >> 8) & 0xFF);
    cmd.cdb[5] = (uint8_t)(block_idx & 0xFF);

    cmd.cdb_len = 16;
    cmd.data_buf = data;
    cmd.data_len = length;
    cmd.direction = 1;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_direct_one_block_erase(int fd, uint32_t block_idx)
{
    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_ERASE_BLK;
    cmd.cdb[2] = (uint8_t)((block_idx >> 24) & 0xFF);
    cmd.cdb[3] = (uint8_t)((block_idx >> 16) & 0xFF);
    cmd.cdb[4] = (uint8_t)((block_idx >> 8) & 0xFF);
    cmd.cdb[5] = (uint8_t)(block_idx & 0xFF);

    cmd.cdb_len = 16;
    cmd.direction = 0;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_skip_sector(int fd, uint32_t sector_lba)
{
    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_BASIC;
    cmd.cdb[2] = (uint8_t)((sector_lba >> 24) & 0xFF);
    cmd.cdb[3] = (uint8_t)((sector_lba >> 16) & 0xFF);
    cmd.cdb[4] = (uint8_t)((sector_lba >> 8) & 0xFF);
    cmd.cdb[5] = (uint8_t)(sector_lba & 0xFF);
    cmd.cdb[14] = 0x05;

    cmd.cdb_len = 16;
    cmd.direction = 0;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_dump_sram(int fd, uint16_t sram_offset, uint8_t *buffer, uint32_t length)
{
    if (!buffer || length == 0) return MASS_STATUS_INVALID_PARAM;

    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_BASIC;
    cmd.cdb[2] = (uint8_t)((sram_offset >> 8) & 0xFF);
    cmd.cdb[3] = (uint8_t)(sram_offset & 0xFF);
    cmd.cdb[4] = (uint8_t)(MASS_CMD_DUMP_SRAM >> 8);
    cmd.cdb[5] = (uint8_t)(MASS_CMD_DUMP_SRAM & 0xFF);

    cmd.cdb_len = 16;
    cmd.data_buf = buffer;
    cmd.data_len = length;
    cmd.direction = 1;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_write_sram(int fd, uint16_t sram_offset, const uint8_t *buffer, uint32_t length)
{
    if (!buffer || length == 0) return MASS_STATUS_INVALID_PARAM;

    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_BASIC;
    cmd.cdb[2] = (uint8_t)((sram_offset >> 8) & 0xFF);
    cmd.cdb[3] = (uint8_t)(sram_offset & 0xFF);
    cmd.cdb[4] = (uint8_t)(MASS_CMD_WRITE_SRAM >> 8);
    cmd.cdb[5] = (uint8_t)(MASS_CMD_WRITE_SRAM & 0xFF);

    cmd.cdb_len = 16;
    cmd.data_buf = (void *)buffer;
    cmd.data_len = length;
    cmd.direction = 2;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_set_feature(int fd, uint8_t feature_id, uint32_t feature_value)
{
    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_BASIC;
    cmd.cdb[1] = feature_id;
    cmd.cdb[2] = (uint8_t)((feature_value >> 24) & 0xFF);
    cmd.cdb[3] = (uint8_t)((feature_value >> 16) & 0xFF);
    cmd.cdb[4] = (uint8_t)((feature_value >> 8) & 0xFF);
    cmd.cdb[5] = (uint8_t)(feature_value & 0xFF);
    cmd.cdb[14] = 0xDB;

    cmd.cdb_len = 16;
    cmd.direction = 0;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_get_set_retry_table(int fd, bool is_write, mass_retry_table_t *table)
{
    if (!table) return MASS_STATUS_INVALID_PARAM;

    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_BASIC;
    cmd.cdb[1] = is_write ? 0x01 : 0x00;
    cmd.cdb[4] = (uint8_t)(MASS_CMD_GET_SET_RETRY_TABLE >> 8);
    cmd.cdb[5] = (uint8_t)(MASS_CMD_GET_SET_RETRY_TABLE & 0xFF);

    cmd.cdb_len = 16;
    cmd.data_buf = table;
    cmd.data_len = sizeof(mass_retry_table_t);
    cmd.direction = is_write ? 2 : 1;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t sort_mark_bad(int fd, uint32_t block_idx)
{
    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_BASIC;
    cmd.cdb[2] = (uint8_t)((block_idx >> 24) & 0xFF);
    cmd.cdb[3] = (uint8_t)((block_idx >> 16) & 0xFF);
    cmd.cdb[4] = (uint8_t)((block_idx >> 8) & 0xFF);
    cmd.cdb[5] = (uint8_t)(block_idx & 0xFF);
    cmd.cdb[14] = 0xE8;

    cmd.cdb_len = 16;
    cmd.direction = 0;

    return mass_scsi_send_command(fd, &cmd);
}

mass_status_t nt_fw_sorting30(int fd, uint8_t sorting_level, uint8_t *sorting_status)
{
    mass_scsi_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));

    cmd.cdb[0] = PHISON_VENDOR_OPCODE_BASIC;
    cmd.cdb[1] = sorting_level;
    cmd.cdb[4] = (uint8_t)(MASS_CMD_FW_SORTING >> 8);
    cmd.cdb[5] = (uint8_t)(MASS_CMD_FW_SORTING & 0xFF);

    cmd.cdb_len = 16;
    if (sorting_status) {
        cmd.data_buf = sorting_status;
        cmd.data_len = 64;
        cmd.direction = 1;
    } else {
        cmd.direction = 0;
    }

    return mass_scsi_send_command(fd, &cmd);
}
