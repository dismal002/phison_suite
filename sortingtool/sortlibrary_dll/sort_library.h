#ifndef SORT_LIBRARY_H
#define SORT_LIBRARY_H

#include "sort_types.h"
#include "sort_flash.h"
#include "sort_sorting.h"
#include "sort_cnt_command.h"
#include "sort_bch.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Sorting Library Version Information Structure */
typedef struct {
    uint8_t major;
    uint8_t minor;
    uint8_t build;
    char version_str[64];
    char build_date[32];
} sort_lib_version_t;

/* Information Table for Sorting Tool Manufacturing Environment */
typedef struct {
    char lot_number[64];
    char pc_number[32];
    char working_number[32];
    char check_file[128];
    char serial_number[64];
    uint32_t total_tested;
    uint32_t total_passed;
    uint32_t total_failed;
} sort_info_table_t;

/* Top-Level Factory Orchestration Functions */
SORT_API int SORT_GetLibraryVersion(sort_lib_version_t *version);
SORT_API int SORT_GetCodeVersionDate(char *out_version_str, int max_len);
SORT_API int CallMassProduction(HANDLE hDevice, const char *ini_path);
SORT_API int CloseMassProduction(HANDLE hDevice);
SORT_API int SyncMassProduction(HANDLE hDevice, void *sync_params);

/* DLL Interface Extensions */
SORT_API int DllGetFlashDataN(HANDLE hDevice, BYTE *out_data, DWORD len);
SORT_API int DllGetFlashDataN1(HANDLE hDevice, BYTE *out_data, DWORD len);
SORT_API int DllGetIDBlock(HANDLE hDevice, BYTE *out_id_block, DWORD len);
SORT_API int DllGetTiming(HANDLE hDevice, sort_flash_timing_t *timing);
SORT_API int DllGetTimingN1(HANDLE hDevice, sort_flash_timing_t *timing);
SORT_API int DllVIDcertification(HANDLE hDevice, WORD vid, WORD pid);
SORT_API int FillInfoTable(const sort_info_table_t *info);
SORT_API int SORT_ISP(HANDLE hDevice, const char *isp_file_path);

#ifdef __cplusplus
}
#endif

#endif /* SORT_LIBRARY_H */
