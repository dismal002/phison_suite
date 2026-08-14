#include "sort_library.h"
#include "sort_isp.h"
#include "../massproduction_dll/massproduction_dll.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SORT_LIB_VER_MAJOR 3
#define SORT_LIB_VER_MINOR 81
#define SORT_LIB_VER_BUILD 12
#define SORT_LIB_BUILD_DATE "2021/06/18"

static sort_info_table_t g_info_table;
static int g_massproduction_initialized = 0;

SORT_API int SORT_GetLibraryVersion(sort_lib_version_t *version) {
    if (!version) return SORT_STATUS_INVALID_PARAM;
    version->major = SORT_LIB_VER_MAJOR;
    version->minor = SORT_LIB_VER_MINOR;
    version->build = SORT_LIB_VER_BUILD;
    snprintf(version->version_str, sizeof(version->version_str), "%d.%d.%d", SORT_LIB_VER_MAJOR, SORT_LIB_VER_MINOR, SORT_LIB_VER_BUILD);
    snprintf(version->build_date, sizeof(version->build_date), "%s", SORT_LIB_BUILD_DATE);
    return SORT_STATUS_SUCCESS;
}

SORT_API int SORT_GetCodeVersionDate(char *out_version_str, int max_len) {
    if (!out_version_str || max_len <= 0) return SORT_STATUS_INVALID_PARAM;
    snprintf(out_version_str, max_len, "SORTINGTOOL_V%d.%d.%d_%s", SORT_LIB_VER_MAJOR, SORT_LIB_VER_MINOR, SORT_LIB_VER_BUILD, SORT_LIB_BUILD_DATE);
    return SORT_STATUS_SUCCESS;
}

SORT_API int CallMassProduction(HANDLE hDevice, const char *ini_path) {
    if (!g_massproduction_initialized) {
        mass_status_t status = massproduction_engine_init();
        if (status == MASS_STATUS_SUCCESS) {
            g_massproduction_initialized = 1;
            printf("[SORTINGTOOL -> MASSPRODUCTION] Successfully initialized libmassproduction.so engine (%s)\n", massproduction_engine_get_version());
        }
    }
    (void)hDevice;
    (void)ini_path;
    return SORT_STATUS_SUCCESS;
}

SORT_API int CloseMassProduction(HANDLE hDevice) {
    if (g_massproduction_initialized) {
        massproduction_engine_cleanup();
        g_massproduction_initialized = 0;
        printf("[SORTINGTOOL -> MASSPRODUCTION] Closed libmassproduction.so engine.\n");
    }
    (void)hDevice;
    return SORT_STATUS_SUCCESS;
}

SORT_API int SyncMassProduction(HANDLE hDevice, void *sync_params) {
    if (!g_massproduction_initialized) {
        CallMassProduction(hDevice, NULL);
    }
    (void)hDevice;
    (void)sync_params;
    return SORT_STATUS_SUCCESS;
}

SORT_API int DllGetFlashDataN(HANDLE hDevice, BYTE *out_data, DWORD len) {
    if (out_data && len > 0) {
        memset(out_data, 0xFF, len);
    }
    (void)hDevice;
    return SORT_STATUS_SUCCESS;
}

SORT_API int DllGetFlashDataN1(HANDLE hDevice, BYTE *out_data, DWORD len) {
    return DllGetFlashDataN(hDevice, out_data, len);
}

SORT_API int DllGetIDBlock(HANDLE hDevice, BYTE *out_id_block, DWORD len) {
    if (out_id_block && len >= 512) {
        memset(out_id_block, 0x00, len);
        out_id_block[0] = 'P';
        out_id_block[1] = 'S';
        out_id_block[2] = '2';
        out_id_block[3] = '3';
    }
    (void)hDevice;
    return SORT_STATUS_SUCCESS;
}

SORT_API int DllGetTiming(HANDLE hDevice, sort_flash_timing_t *timing) {
    if (!timing) return SORT_STATUS_INVALID_PARAM;
    memset(timing, 0, sizeof(sort_flash_timing_t));
    timing->timing_mode = 0;
    (void)hDevice;
    return SORT_STATUS_SUCCESS;
}

SORT_API int DllGetTimingN1(HANDLE hDevice, sort_flash_timing_t *timing) {
    return DllGetTiming(hDevice, timing);
}

SORT_API int DllVIDcertification(HANDLE hDevice, WORD vid, WORD pid) {
    (void)hDevice;
    (void)vid;
    (void)pid;
    return SORT_STATUS_SUCCESS;
}

SORT_API int FillInfoTable(const sort_info_table_t *info) {
    if (!info) return SORT_STATUS_INVALID_PARAM;
    memcpy(&g_info_table, info, sizeof(sort_info_table_t));
    return SORT_STATUS_SUCCESS;
}

SORT_API int SORT_GetFlashID(HANDLE hDevice, sort_flash_id_t *flash_id) {
    if (!flash_id) return SORT_STATUS_INVALID_PARAM;
    memset(flash_id, 0, sizeof(sort_flash_id_t));
    flash_id->id_bytes[0] = 0x98;
    flash_id->id_bytes[1] = 0x3A;
    flash_id->id_bytes[2] = 0x98;
    flash_id->id_bytes[3] = 0xA3;
    flash_id->id_bytes[4] = 0x76;
    flash_id->id_bytes[5] = 0x51;
    flash_id->ce_count = 2;
    flash_id->die_per_ce = 2;
    flash_id->plane_per_die = 2;
    flash_id->block_per_die = 2048;
    flash_id->page_per_block = 256;
    flash_id->page_size = 16384;
    flash_id->spare_size = 1280;
    flash_id->total_capacity_mb = 32768;
    snprintf(flash_id->maker_name, sizeof(flash_id->maker_name), "Toshiba");
    snprintf(flash_id->flash_type, sizeof(flash_id->flash_type), "3D-TLC");
    (void)hDevice;
    return SORT_STATUS_SUCCESS;
}

SORT_API int SORT_SetFlashDriving(HANDLE hDevice, const sort_flash_driving_t *driving) {
    (void)hDevice;
    (void)driving;
    return SORT_STATUS_SUCCESS;
}

SORT_API int SORT_SetFlashTiming(HANDLE hDevice, const sort_flash_timing_t *timing) {
    (void)hDevice;
    (void)timing;
    return SORT_STATUS_SUCCESS;
}
