#ifndef SORT_SORTING_H
#define SORT_SORTING_H

#include "sort_types.h"
#include "sort_flash.h"

#ifdef __cplusplus
extern "C" {
#endif

/* BIN Classification Definitions */
#define SORT_BIN_PASS             0
#define SORT_BIN_1                1
#define SORT_BIN_2                2
#define SORT_BIN_3                3
#define SORT_BIN_4                4
#define SORT_BIN_5                5
#define SORT_BIN_6                6
#define SORT_BIN_7                7
#define SORT_BIN_8                8
#define SORT_BIN_9                9
#define SORT_BIN_10               10
#define SORT_BIN_11               11
#define SORT_BIN_12               12
#define SORT_BIN_13               13
#define SORT_BIN_14               14
#define SORT_BIN_15               15
#define SORT_BIN_FAIL             0xFF

/* Pretest Level Modes */
#define SORT_PRETEST_MODE_LOW_LEVEL   0   /* Low Level Format & Scan */
#define SORT_PRETEST_MODE_HIGH_LEVEL  1   /* High Level Pretest */
#define SORT_PRETEST_MODE_SORTING_P1  2   /* PreTest Phase 1 */
#define SORT_PRETEST_MODE_SORTING_P2  3   /* PreTest Phase 2 */
#define SORT_PRETEST_MODE_FULL_SCAN   4   /* Full Die / Block Read Test */
#define SORT_PRETEST_MODE_FAST        5   /* Quick Table Verification */

/* Controller Model IDs */
#define SORT_CTRL_PS2251_67       0x2267
#define SORT_CTRL_PS2251_68       0x2268
#define SORT_CTRL_PS2251_03       0x2303
#define SORT_CTRL_PS2251_07       0x2307
#define SORT_CTRL_PS2309_19       0x2319

/* Sorting & Pretest Configuration Parameters */
typedef struct {
    WORD controller_model;    /* SORT_CTRL_* */
    BYTE pretest_mode;        /* SORT_PRETEST_MODE_* */
    BYTE force_old_algo;      /* 1 to use legacy sorting algorithm */
    BYTE ecc_check_level;     /* Max allowed ECC errors per page/block */
    WORD max_bad_blocks;      /* Maximum allowed bad block count per die */
    DWORD erase_test_count;   /* Erase test cycles */
    DWORD write_test_count;   /* Write test cycles */
    BYTE enable_2bc_mode;     /* Enable 2BC Mode */
    BYTE enable_d2_manual_bc; /* Manual BC override */
    BYTE preformat_target_cap;/* Target capacity threshold */
    BYTE disable_bg_merge;    /* Background merge disable flag */
    char ini_filepath[256];   /* Path to SORT_ISP.ini or sorting config INI */
} sort_sorting_config_t;

/* BIN Capacity & Result Info */
typedef struct {
    BYTE assigned_bin;        /* Final BIN assignment */
    DWORD good_block_count;   /* Number of verified good blocks */
    DWORD bad_block_count;    /* Number of bad blocks marked */
    DWORD usable_capacity_mb; /* Usable drive capacity after sorting */
    WORD max_ecc_bits_seen;   /* Peak ECC bit error count encountered */
    BYTE sorting_passed;      /* TRUE if drive meets factory target criteria */
} sort_sorting_result_t;

/* Bad Block Table Entry */
typedef struct {
    WORD block_num;
    BYTE die_num;
    BYTE ce_num;
    BYTE is_bad;              /* 1 if bad block, 0 if good */
    BYTE fail_reason;         /* 1=Erase Fail, 2=Write Fail, 3=ECC Threshold Exceeded */
} sort_bbt_entry_t;

/* Core Pretest & Sorting Function Declarations */
SORT_API int PhisonPretest(HANDLE hDevice, const sort_sorting_config_t *config, sort_sorting_result_t *result);
SORT_API int Pretest256MBC(HANDLE hDevice, BYTE ce, BYTE die, sort_sorting_result_t *result);
SORT_API int PretestEMBCSetV2(HANDLE hDevice, const sort_sorting_config_t *config);
SORT_API int GetBBT(HANDLE hDevice, BYTE ce, BYTE die, sort_bbt_entry_t *bbt_buffer, WORD max_entries, WORD *out_count);
SORT_API int EraseAllBlock(HANDLE hDevice, BYTE ce, BYTE die);
SORT_API int EraseCheck(HANDLE hDevice, BYTE ce, BYTE die, WORD block_num, BYTE *out_status);
SORT_API int SetD1EraseCnt(HANDLE hDevice, DWORD erase_count);
SORT_API int SetD1WriteCnt(HANDLE hDevice, DWORD write_count);
SORT_API int SetDRPage(HANDLE hDevice, WORD page_num);
SORT_API int SetMBC(HANDLE hDevice, BYTE mbc_mode);
SORT_API int SetEccCheckD1(HANDLE hDevice, BYTE max_ecc_bits);
SORT_API int SetSwEccIB(HANDLE hDevice, BYTE enable_sw_ecc);

/* Controller Family Specific Sorting Handlers */
SORT_API int C2267FlashSorting(HANDLE hDevice, const sort_sorting_config_t *cfg, sort_sorting_result_t *res);
SORT_API int C2268FlashSorting(HANDLE hDevice, const sort_sorting_config_t *cfg, sort_sorting_result_t *res);
SORT_API int C2303FlashSorting(HANDLE hDevice, const sort_sorting_config_t *cfg, sort_sorting_result_t *res);
SORT_API int C2307FlashSorting(HANDLE hDevice, const sort_sorting_config_t *cfg, sort_sorting_result_t *res);
SORT_API int C2319FlashSorting(HANDLE hDevice, const sort_sorting_config_t *cfg, sort_sorting_result_t *res);
SORT_API int Micron16nmTLCFlashSorting(HANDLE hDevice, const sort_sorting_config_t *cfg, sort_sorting_result_t *res);
SORT_API int DoSortingModeA(HANDLE hDevice, const sort_sorting_config_t *cfg, sort_sorting_result_t *res);

#ifdef __cplusplus
}
#endif

#endif /* SORT_SORTING_H */
