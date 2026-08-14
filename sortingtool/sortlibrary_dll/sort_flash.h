#ifndef SORT_FLASH_H
#define SORT_FLASH_H

#include "sort_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Flash ID Structure (ID Bytes B0-B5 and CE) */
typedef struct {
    BYTE id_bytes[6];    /* Flash ID B0, B1, B2, B3, B4, B5 */
    BYTE ce_count;       /* Number of Chip Enables */
    BYTE die_per_ce;     /* Number of Dies per CE */
    BYTE plane_per_die;  /* Planes per Die (1, 2, 4) */
    WORD block_per_die;  /* Total blocks per die */
    WORD page_per_block; /* Pages per block */
    WORD page_size;      /* Page size in bytes (e.g. 4096, 8192, 16384) */
    WORD spare_size;     /* Spare OOB size per page */
    DWORD total_capacity_mb; /* Total raw capacity in Megabytes */
    char maker_name[32]; /* NAND Manufacturer (Toshiba, SanDisk, Micron, Intel, Hynix, SK) */
    char flash_type[32]; /* SLC, MLC, TLC, QLC, 3D-NAND */
} sort_flash_id_t;

/* Flash Signal & Driving Configuration */
typedef struct {
    BYTE driving_ma;       /* Driving current in mA */
    BYTE data_bus_driving; /* Data bus driving level */
    BYTE lowbus_driving;   /* Low bus driving level */
    BYTE general_driving;  /* General driving strength */
    BYTE page_a_map;       /* Page A mapping flag */
} sort_flash_driving_t;

/* Flash Timing Configuration */
typedef struct {
    BYTE timing_mode;      /* Default timing mode or custom */
    BYTE timing_105;
    BYTE timing_106;
    BYTE timing_109;
    BYTE timing_10a;
    BYTE timing_10b;
    BYTE timing_10c;
    BYTE timing_10d;
    BYTE timing_f4;
    BYTE timing_f5;
} sort_flash_timing_t;

/* Function Declarations for Flash Querying */
SORT_API int SORT_GetFlashID(HANDLE hDevice, sort_flash_id_t *flash_id);
SORT_API int SORT_SetFlashDriving(HANDLE hDevice, const sort_flash_driving_t *driving);
SORT_API int SORT_SetFlashTiming(HANDLE hDevice, const sort_flash_timing_t *timing);

#ifdef __cplusplus
}
#endif

#endif /* SORT_FLASH_H */
