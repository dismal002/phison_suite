#ifndef ST_LIBRARY_H
#define ST_LIBRARY_H

#include "st_types.h"
#include "st_flash.h"
#include "st_sorting.h"
#include "st_cnt_command.h"
#include "st_bch.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ST Library Version Information Structure */
typedef struct {
    uint8_t major;
    uint8_t minor;
    uint8_t build;
    char version_str[64];
    char build_date[32];
} st_lib_version_t;

/* Information Table for STTOOL Manufacturing Environment */
typedef struct {
    char lot_number[64];
    char pc_number[32];
    char working_number[32];
    char check_file[128];
    char serial_number[64];
    uint32_t total_tested;
    uint32_t total_passed;
    uint32_t total_failed;
} st_info_table_t;

/* Top-Level Factory Orchestration Functions */
ST_API int ST_GetLibraryVersion(st_lib_version_t *version);
ST_API int ST_GetCodeVersionDate(char *out_version_str, int max_len);
ST_API int CallMPAll(HANDLE hDevice, const char *ini_path);
ST_API int CloseMPAll(HANDLE hDevice);
ST_API int SyncMPAll(HANDLE hDevice, void *sync_params);

/* DLL Interface Extensions */
ST_API int DllGetFlashDataN(HANDLE hDevice, BYTE *out_data, DWORD len);
ST_API int DllGetFlashDataN1(HANDLE hDevice, BYTE *out_data, DWORD len);
ST_API int DllGetIDBlock(HANDLE hDevice, BYTE *out_id_block, DWORD len);
ST_API int DllGetTiming(HANDLE hDevice, st_flash_timing_t *timing);
ST_API int DllGetTimingN1(HANDLE hDevice, st_flash_timing_t *timing);
ST_API int DllVIDcertification(HANDLE hDevice, WORD vid, WORD pid);
ST_API int FillInfoTable(const st_info_table_t *info);
ST_API int ST_ISP(HANDLE hDevice, const char *isp_file_path);

#ifdef __cplusplus
}
#endif

#endif /* ST_LIBRARY_H */
