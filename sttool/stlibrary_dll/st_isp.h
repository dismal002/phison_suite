#ifndef ST_ISP_H
#define ST_ISP_H

#include "st_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char burner_filename[256];
    char isp_filename[256];
    DWORD payload_size;
    BYTE is_loaded;
} st_isp_info_t;

/**
 * @brief Initialize and download ISP burner firmware payload to controller SRAM
 * 
 * @param hDevice Device handle (/dev/sg*)
 * @param isp_ini_path Path to ST_ISP.ini or directory containing ISP_INFO
 * @return ST_STATUS_SUCCESS on successful upload and ISP jump, error code on failure
 */
ST_API int ST_ISP(HANDLE hDevice, const char *isp_ini_path);

/**
 * @brief Directly download a binary burner file to controller SRAM
 * 
 * @param hDevice Device handle
 * @param burner_bin_path Path to .bin burner file
 * @return ST_STATUS_SUCCESS on success
 */
ST_API int ST_ISPDownloadBurner(HANDLE hDevice, const char *burner_bin_path);

/**
 * @brief Send jump command to switch controller from BootROM mode to ISP mode
 * 
 * @param hDevice Device handle
 * @return ST_STATUS_SUCCESS on success
 */
ST_API int ST_JumpISPMode(HANDLE hDevice);

#ifdef __cplusplus
}
#endif

#endif /* ST_ISP_H */
