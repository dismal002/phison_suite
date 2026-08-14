#ifndef SORT_CNT_COMMAND_H
#define SORT_CNT_COMMAND_H

#include "sort_types.h"
#include "sort_flash.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Phison Vendor SCSI Opcodes for Sorting Tool */
#define SORT_CMD_VENDOR_PASS_THROUGH   0x06
#define SORT_SUBCMD_READ_PAGE          0xD0
#define SORT_SUBCMD_WRITE_PAGE         0xD1
#define SORT_SUBCMD_ERASE_BLOCK        0xD2
#define SORT_SUBCMD_DUMP_SRAM          0xD3
#define SORT_SUBCMD_WRITE_SRAM         0xD4
#define SORT_SUBCMD_POLL_STATUS        0xD5
#define SORT_SUBCMD_SET_FEATURE        0xD6
#define SORT_SUBCMD_GET_FEATURE        0xD7
#define SORT_SUBCMD_WRITE_IB           0xD8
#define SORT_SUBCMD_MARK_BAD           0xD9
#define SORT_SUBCMD_RETRY_TABLE        0xDA
#define SORT_SUBCMD_BLOCK_WRITE_PAGE   0xDB

/* Low-level Flash Page/Block Operations */
SORT_API int SORT_DirectPageRead(HANDLE hDevice, BYTE ce, BYTE die, WORD block, WORD page, BYTE *out_buffer, DWORD buffer_len);
SORT_API int SORT_DirectPageWrite(HANDLE hDevice, BYTE ce, BYTE die, WORD block, WORD page, const BYTE *in_buffer, DWORD buffer_len);
SORT_API int SORT_DirectOneBlockRead(HANDLE hDevice, BYTE ce, BYTE die, WORD block, BYTE *out_buffer, DWORD buffer_len);
SORT_API int SORT_DirectOneBlockWrite(HANDLE hDevice, BYTE ce, BYTE die, WORD block, const BYTE *in_buffer, DWORD buffer_len);
SORT_API int SORT_DirectOneBlockErase(HANDLE hDevice, BYTE ce, BYTE die, WORD block, int *out_res);

/* SRAM / Controller Buffer Commands */
SORT_API int SORT_DumpSRAM(HANDLE hDevice, DWORD offset, BYTE *out_buffer, DWORD length);
SORT_API int SORT_WriteSRAM(HANDLE hDevice, DWORD offset, const BYTE *in_buffer, DWORD length);
SORT_API int SORT_SetSram(HANDLE hDevice, DWORD address, DWORD value);

/* Internal Block & Bad Block Operations */
SORT_API int SORT_WriteIB(HANDLE hDevice, BYTE ce, BYTE die, WORD block, const BYTE *ib_data, DWORD len);
SORT_API int SORT_MarkBad(HANDLE hDevice, BYTE ce, BYTE die, WORD block);
SORT_API int SORT_SkipSector(HANDLE hDevice, DWORD sector_num);

/* Retry & Feature Configuration Commands */
SORT_API int SORT_GetSetRetryTable(HANDLE hDevice, BYTE mode, BYTE *table_buf, DWORD buf_len);
SORT_API int SORT_PBADieGetSet(HANDLE hDevice, BYTE mode, BYTE ce, BYTE die, BYTE *pbadie, int *out_res);
SORT_API int SORT_APGetSetFeature(HANDLE hDevice, BYTE mode, DWORD feature_id, DWORD *value);
SORT_API int SORT_SetFeature(HANDLE hDevice, DWORD feature_id, DWORD value);
SORT_API int SORT_SetFeature1(HANDLE hDevice, DWORD feature_id, DWORD value);
SORT_API int SORT_SetGet_Parameter(HANDLE hDevice, BYTE mode, DWORD param_id, void *param_buf, DWORD buf_len);
SORT_API int SORT_PollStatus3(HANDLE hDevice, BYTE ce, BYTE die, DWORD *out_status);
SORT_API int SORT_BlockWriteByPage(HANDLE hDevice, BYTE ce, BYTE die, WORD block, const BYTE *data_buf, DWORD data_len);

#ifdef __cplusplus
}
#endif

#endif /* SORT_CNT_COMMAND_H */
