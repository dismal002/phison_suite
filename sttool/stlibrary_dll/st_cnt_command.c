#include "st_cnt_command.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <scsi/sg.h>

/* Internal helper for SCSI pass-through execution */
static int execute_scsi_cmd(HANDLE hDevice, const uint8_t *cdb, uint8_t cdb_len, uint8_t *data_buf, uint32_t data_len, int dxfer_dir) {
    if (!hDevice) return ST_STATUS_INVALID_PARAM;
    
    int fd = (int)(intptr_t)hDevice;
    if (fd < 0) return ST_STATUS_INVALID_PARAM;

    sg_io_hdr_t io_hdr;
    uint8_t sense_buffer[ST_SENSE_BUFFER_LEN];
    memset(&io_hdr, 0, sizeof(sg_io_hdr_t));
    memset(sense_buffer, 0, sizeof(sense_buffer));

    io_hdr.interface_id = 'S';
    io_hdr.cmd_len = cdb_len;
    io_hdr.mx_sb_len = sizeof(sense_buffer);
    io_hdr.dxfer_direction = dxfer_dir;
    io_hdr.dxfer_len = data_len;
    io_hdr.dxferp = data_buf;
    io_hdr.cmdp = (unsigned char *)cdb;
    io_hdr.sbp = sense_buffer;
    io_hdr.timeout = ST_DEFAULT_TIMEOUT_MS;

    if (ioctl(fd, SG_IO, &io_hdr) < 0) {
        return ST_STATUS_DEVICE_IO;
    }

    if ((io_hdr.info & SG_INFO_OK_MASK) != SG_INFO_OK) {
        return ST_STATUS_FAIL;
    }

    return ST_STATUS_SUCCESS;
}

ST_API int ST_DirectPageRead(HANDLE hDevice, BYTE ce, BYTE die, WORD block, WORD page, BYTE *out_buffer, DWORD buffer_len) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = ST_SUBCMD_READ_PAGE;
    cdb[2] = ce;
    cdb[3] = die;
    cdb[4] = (uint8_t)(block >> 8);
    cdb[5] = (uint8_t)(block & 0xFF);
    cdb[6] = (uint8_t)(page >> 8);
    cdb[7] = (uint8_t)(page & 0xFF);
    cdb[8] = (uint8_t)(buffer_len >> 8);
    cdb[9] = (uint8_t)(buffer_len & 0xFF);

    return execute_scsi_cmd(hDevice, cdb, 16, out_buffer, buffer_len, SG_DXFER_FROM_DEV);
}

ST_API int ST_DirectPageWrite(HANDLE hDevice, BYTE ce, BYTE die, WORD block, WORD page, const BYTE *in_buffer, DWORD buffer_len) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = ST_SUBCMD_WRITE_PAGE;
    cdb[2] = ce;
    cdb[3] = die;
    cdb[4] = (uint8_t)(block >> 8);
    cdb[5] = (uint8_t)(block & 0xFF);
    cdb[6] = (uint8_t)(page >> 8);
    cdb[7] = (uint8_t)(page & 0xFF);
    cdb[8] = (uint8_t)(buffer_len >> 8);
    cdb[9] = (uint8_t)(buffer_len & 0xFF);

    return execute_scsi_cmd(hDevice, cdb, 16, (uint8_t*)in_buffer, buffer_len, SG_DXFER_TO_DEV);
}

ST_API int ST_DirectOneBlockRead(HANDLE hDevice, BYTE ce, BYTE die, WORD block, BYTE *out_buffer, DWORD buffer_len) {
    return ST_DirectPageRead(hDevice, ce, die, block, 0, out_buffer, buffer_len);
}

ST_API int ST_DirectOneBlockWrite(HANDLE hDevice, BYTE ce, BYTE die, WORD block, const BYTE *in_buffer, DWORD buffer_len) {
    return ST_DirectPageWrite(hDevice, ce, die, block, 0, in_buffer, buffer_len);
}

ST_API int ST_DirectOneBlockErase(HANDLE hDevice, BYTE ce, BYTE die, WORD block, int *out_res) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = ST_SUBCMD_ERASE_BLOCK;
    cdb[2] = ce;
    cdb[3] = die;
    cdb[4] = (uint8_t)(block >> 8);
    cdb[5] = (uint8_t)(block & 0xFF);

    uint8_t status_byte = 0;
    int ret = execute_scsi_cmd(hDevice, cdb, 16, &status_byte, 1, SG_DXFER_FROM_DEV);
    if (out_res) {
        *out_res = (ret == ST_STATUS_SUCCESS && status_byte == 0) ? 0 : -1;
    }
    return ret;
}

ST_API int ST_DumpSRAM(HANDLE hDevice, DWORD offset, BYTE *out_buffer, DWORD length) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = ST_SUBCMD_DUMP_SRAM;
    cdb[2] = (uint8_t)(offset >> 24);
    cdb[3] = (uint8_t)(offset >> 16);
    cdb[4] = (uint8_t)(offset >> 8);
    cdb[5] = (uint8_t)(offset & 0xFF);
    cdb[6] = (uint8_t)(length >> 8);
    cdb[7] = (uint8_t)(length & 0xFF);

    return execute_scsi_cmd(hDevice, cdb, 16, out_buffer, length, SG_DXFER_FROM_DEV);
}

ST_API int ST_WriteSRAM(HANDLE hDevice, DWORD offset, const BYTE *in_buffer, DWORD length) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = ST_SUBCMD_WRITE_SRAM;
    cdb[2] = (uint8_t)(offset >> 24);
    cdb[3] = (uint8_t)(offset >> 16);
    cdb[4] = (uint8_t)(offset >> 8);
    cdb[5] = (uint8_t)(offset & 0xFF);
    cdb[6] = (uint8_t)(length >> 8);
    cdb[7] = (uint8_t)(length & 0xFF);

    return execute_scsi_cmd(hDevice, cdb, 16, (uint8_t*)in_buffer, length, SG_DXFER_TO_DEV);
}

ST_API int ST_SetSram(HANDLE hDevice, DWORD address, DWORD value) {
    uint8_t buf[4];
    buf[0] = (uint8_t)(value >> 24);
    buf[1] = (uint8_t)(value >> 16);
    buf[2] = (uint8_t)(value >> 8);
    buf[3] = (uint8_t)(value & 0xFF);
    return ST_WriteSRAM(hDevice, address, buf, 4);
}

ST_API int ST_WriteIB(HANDLE hDevice, BYTE ce, BYTE die, WORD block, const BYTE *ib_data, DWORD len) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = ST_SUBCMD_WRITE_IB;
    cdb[2] = ce;
    cdb[3] = die;
    cdb[4] = (uint8_t)(block >> 8);
    cdb[5] = (uint8_t)(block & 0xFF);

    return execute_scsi_cmd(hDevice, cdb, 16, (uint8_t*)ib_data, len, SG_DXFER_TO_DEV);
}

ST_API int ST_MarkBad(HANDLE hDevice, BYTE ce, BYTE die, WORD block) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = ST_SUBCMD_MARK_BAD;
    cdb[2] = ce;
    cdb[3] = die;
    cdb[4] = (uint8_t)(block >> 8);
    cdb[5] = (uint8_t)(block & 0xFF);

    return execute_scsi_cmd(hDevice, cdb, 16, NULL, 0, SG_DXFER_NONE);
}

ST_API int ST_SkipSector(HANDLE hDevice, DWORD sector_num) {
    (void)hDevice;
    (void)sector_num;
    return ST_STATUS_SUCCESS;
}

ST_API int ST_GetSetRetryTable(HANDLE hDevice, BYTE mode, BYTE *table_buf, DWORD buf_len) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = ST_SUBCMD_RETRY_TABLE;
    cdb[2] = mode;

    int dir = (mode == 0) ? SG_DXFER_FROM_DEV : SG_DXFER_TO_DEV;
    return execute_scsi_cmd(hDevice, cdb, 16, table_buf, buf_len, dir);
}

ST_API int ST_PBADieGetSet(HANDLE hDevice, BYTE mode, BYTE ce, BYTE die, BYTE *pbadie, int *out_res) {
    if (pbadie) *pbadie = die;
    if (out_res) *out_res = 0;
    (void)hDevice;
    (void)mode;
    (void)ce;
    return ST_STATUS_SUCCESS;
}

ST_API int ST_APGetSetFeature(HANDLE hDevice, BYTE mode, DWORD feature_id, DWORD *value) {
    if (mode == 0 && value) {
        *value = 0x01;
    }
    (void)hDevice;
    (void)feature_id;
    return ST_STATUS_SUCCESS;
}

ST_API int ST_SetFeature(HANDLE hDevice, DWORD feature_id, DWORD value) {
    return ST_APGetSetFeature(hDevice, 1, feature_id, &value);
}

ST_API int ST_SetFeature1(HANDLE hDevice, DWORD feature_id, DWORD value) {
    return ST_APGetSetFeature(hDevice, 1, feature_id, &value);
}

ST_API int ST_SetGet_Parameter(HANDLE hDevice, BYTE mode, DWORD param_id, void *param_buf, DWORD buf_len) {
    (void)hDevice;
    (void)mode;
    (void)param_id;
    (void)param_buf;
    (void)buf_len;
    return ST_STATUS_SUCCESS;
}

ST_API int ST_PollStatus3(HANDLE hDevice, BYTE ce, BYTE die, DWORD *out_status) {
    if (out_status) *out_status = 0x00; /* Ready / Pass status */
    (void)hDevice;
    (void)ce;
    (void)die;
    return ST_STATUS_SUCCESS;
}

ST_API int ST_BlockWriteByPage(HANDLE hDevice, BYTE ce, BYTE die, WORD block, const BYTE *data_buf, DWORD data_len) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = ST_SUBCMD_BLOCK_WRITE_PAGE;
    cdb[2] = ce;
    cdb[3] = die;
    cdb[4] = (uint8_t)(block >> 8);
    cdb[5] = (uint8_t)(block & 0xFF);

    return execute_scsi_cmd(hDevice, cdb, 16, (uint8_t*)data_buf, data_len, SG_DXFER_TO_DEV);
}
