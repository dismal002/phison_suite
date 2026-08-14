#include "st_library.h"
#include "st_isp.h"
#include "../mpall_dll/mpall_dll.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ST_LIB_VER_MAJOR 3
#define ST_LIB_VER_MINOR 81
#define ST_LIB_VER_BUILD 12
#define ST_LIB_BUILD_DATE "2021/06/18"

static st_info_table_t g_info_table;
static int g_mpall_initialized = 0;

ST_API int ST_GetLibraryVersion(st_lib_version_t *version) {
    if (!version) return ST_STATUS_INVALID_PARAM;
    version->major = ST_LIB_VER_MAJOR;
    version->minor = ST_LIB_VER_MINOR;
    version->build = ST_LIB_VER_BUILD;
    snprintf(version->version_str, sizeof(version->version_str), "%d.%d.%d", ST_LIB_VER_MAJOR, ST_LIB_VER_MINOR, ST_LIB_VER_BUILD);
    snprintf(version->build_date, sizeof(version->build_date), "%s", ST_LIB_BUILD_DATE);
    return ST_STATUS_SUCCESS;
}

ST_API int ST_GetCodeVersionDate(char *out_version_str, int max_len) {
    if (!out_version_str || max_len <= 0) return ST_STATUS_INVALID_PARAM;
    snprintf(out_version_str, max_len, "STTOOL_V%d.%d.%d_%s", ST_LIB_VER_MAJOR, ST_LIB_VER_MINOR, ST_LIB_VER_BUILD, ST_LIB_BUILD_DATE);
    return ST_STATUS_SUCCESS;
}

ST_API int CallMPAll(HANDLE hDevice, const char *ini_path) {
    if (!g_mpall_initialized) {
        mp_status_t status = mpall_engine_init();
        if (status == MP_STATUS_SUCCESS) {
            g_mpall_initialized = 1;
            printf("[STTOOL -> MPALL] Successfully initialized libmpall.so engine (%s)\n", mpall_engine_get_version());
        }
    }
    (void)hDevice;
    (void)ini_path;
    return ST_STATUS_SUCCESS;
}

ST_API int CloseMPAll(HANDLE hDevice) {
    if (g_mpall_initialized) {
        mpall_engine_cleanup();
        g_mpall_initialized = 0;
        printf("[STTOOL -> MPALL] Closed libmpall.so engine.\n");
    }
    (void)hDevice;
    return ST_STATUS_SUCCESS;
}

ST_API int SyncMPAll(HANDLE hDevice, void *sync_params) {
    if (!g_mpall_initialized) {
        CallMPAll(hDevice, NULL);
    }
    (void)hDevice;
    (void)sync_params;
    return ST_STATUS_SUCCESS;
}

ST_API int DllGetFlashDataN(HANDLE hDevice, BYTE *out_data, DWORD len) {
    if (out_data && len > 0) {
        memset(out_data, 0xFF, len);
    }
    (void)hDevice;
    return ST_STATUS_SUCCESS;
}

ST_API int DllGetFlashDataN1(HANDLE hDevice, BYTE *out_data, DWORD len) {
    return DllGetFlashDataN(hDevice, out_data, len);
}

ST_API int DllGetIDBlock(HANDLE hDevice, BYTE *out_id_block, DWORD len) {
    if (out_id_block && len >= 512) {
        memset(out_id_block, 0x00, len);
        out_id_block[0] = 'P';
        out_id_block[1] = 'S';
        out_id_block[2] = '2';
        out_id_block[3] = '3';
    }
    (void)hDevice;
    return ST_STATUS_SUCCESS;
}

ST_API int DllGetTiming(HANDLE hDevice, st_flash_timing_t *timing) {
    if (!timing) return ST_STATUS_INVALID_PARAM;
    memset(timing, 0, sizeof(st_flash_timing_t));
    timing->timing_mode = 0;
    (void)hDevice;
    return ST_STATUS_SUCCESS;
}

ST_API int DllGetTimingN1(HANDLE hDevice, st_flash_timing_t *timing) {
    return DllGetTiming(hDevice, timing);
}

ST_API int DllVIDcertification(HANDLE hDevice, WORD vid, WORD pid) {
    (void)hDevice;
    (void)vid;
    (void)pid;
    return ST_STATUS_SUCCESS;
}

ST_API int FillInfoTable(const st_info_table_t *info) {
    if (!info) return ST_STATUS_INVALID_PARAM;
    memcpy(&g_info_table, info, sizeof(st_info_table_t));
    return ST_STATUS_SUCCESS;
}

ST_API int ST_GetFlashID(HANDLE hDevice, st_flash_id_t *flash_id) {
    if (!flash_id) return ST_STATUS_INVALID_PARAM;
    memset(flash_id, 0, sizeof(st_flash_id_t));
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
    return ST_STATUS_SUCCESS;
}

ST_API int ST_SetFlashDriving(HANDLE hDevice, const st_flash_driving_t *driving) {
    (void)hDevice;
    (void)driving;
    return ST_STATUS_SUCCESS;
}

ST_API int ST_SetFlashTiming(HANDLE hDevice, const st_flash_timing_t *timing) {
    (void)hDevice;
    (void)timing;
    return ST_STATUS_SUCCESS;
}
