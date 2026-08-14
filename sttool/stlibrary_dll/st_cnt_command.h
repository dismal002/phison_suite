#ifndef ST_CNT_COMMAND_H
#define ST_CNT_COMMAND_H

#include "st_types.h"
#include "st_flash.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Phison Vendor SCSI Opcodes for STTOOL */
#define ST_CMD_VENDOR_PASS_THROUGH   0x06
#define ST_SUBCMD_READ_PAGE          0xD0
#define ST_SUBCMD_WRITE_PAGE         0xD1
#define ST_SUBCMD_ERASE_BLOCK        0xD2
#define ST_SUBCMD_DUMP_SRAM          0xD3
#define ST_SUBCMD_WRITE_SRAM         0xD4
#define ST_SUBCMD_POLL_STATUS        0xD5
#define ST_SUBCMD_SET_FEATURE        0xD6
#define ST_SUBCMD_GET_FEATURE        0xD7
#define ST_SUBCMD_WRITE_IB           0xD8
#define ST_SUBCMD_MARK_BAD           0xD9
#define ST_SUBCMD_RETRY_TABLE        0xDA
#define ST_SUBCMD_BLOCK_WRITE_PAGE   0xDB

/* Low-level Flash Page/Block Operations */
ST_API int ST_DirectPageRead(HANDLE hDevice, BYTE ce, BYTE die, WORD block, WORD page, BYTE *out_buffer, DWORD buffer_len);
ST_API int ST_DirectPageWrite(HANDLE hDevice, BYTE ce, BYTE die, WORD block, WORD page, const BYTE *in_buffer, DWORD buffer_len);
ST_API int ST_DirectOneBlockRead(HANDLE hDevice, BYTE ce, BYTE die, WORD block, BYTE *out_buffer, DWORD buffer_len);
ST_API int ST_DirectOneBlockWrite(HANDLE hDevice, BYTE ce, BYTE die, WORD block, const BYTE *in_buffer, DWORD buffer_len);
ST_API int ST_DirectOneBlockErase(HANDLE hDevice, BYTE ce, BYTE die, WORD block, int *out_res);

/* SRAM / Controller Buffer Commands */
ST_API int ST_DumpSRAM(HANDLE hDevice, DWORD offset, BYTE *out_buffer, DWORD length);
ST_API int ST_WriteSRAM(HANDLE hDevice, DWORD offset, const BYTE *in_buffer, DWORD length);
ST_API int ST_SetSram(HANDLE hDevice, DWORD address, DWORD value);

/* Internal Block & Bad Block Operations */
ST_API int ST_WriteIB(HANDLE hDevice, BYTE ce, BYTE die, WORD block, const BYTE *ib_data, DWORD len);
ST_API int ST_MarkBad(HANDLE hDevice, BYTE ce, BYTE die, WORD block);
ST_API int ST_SkipSector(HANDLE hDevice, DWORD sector_num);

/* Retry & Feature Configuration Commands */
ST_API int ST_GetSetRetryTable(HANDLE hDevice, BYTE mode, BYTE *table_buf, DWORD buf_len);
ST_API int ST_PBADieGetSet(HANDLE hDevice, BYTE mode, BYTE ce, BYTE die, BYTE *pbadie, int *out_res);
ST_API int ST_APGetSetFeature(HANDLE hDevice, BYTE mode, DWORD feature_id, DWORD *value);
ST_API int ST_SetFeature(HANDLE hDevice, DWORD feature_id, DWORD value);
ST_API int ST_SetFeature1(HANDLE hDevice, DWORD feature_id, DWORD value);
ST_API int ST_SetGet_Parameter(HANDLE hDevice, BYTE mode, DWORD param_id, void *param_buf, DWORD buf_len);
ST_API int ST_PollStatus3(HANDLE hDevice, BYTE ce, BYTE die, DWORD *out_status);
ST_API int ST_BlockWriteByPage(HANDLE hDevice, BYTE ce, BYTE die, WORD block, const BYTE *data_buf, DWORD data_len);

#ifdef __cplusplus
}
#endif

#endif /* ST_CNT_COMMAND_H */
