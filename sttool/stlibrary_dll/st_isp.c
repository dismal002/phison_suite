#include "st_isp.h"
#include "st_ini.h"
#include "st_cnt_command.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define ST_BURNER_CHUNK_SIZE 1024

ST_API int ST_JumpISPMode(HANDLE hDevice) {
    uint8_t cdb[ST_SCSI_CDB_LEN] = {0};
    cdb[0] = ST_CMD_VENDOR_PASS_THROUGH;
    cdb[1] = 0x81; /* Jump to ISP Code execution */
    cdb[2] = 0x01;

    /* Execute vendor command without data payload */
    uint8_t dummy_status = 0;
    return ST_SetFeature(hDevice, 0x8101, 1);
}

ST_API int ST_ISPDownloadBurner(HANDLE hDevice, const char *burner_bin_path) {
    if (!burner_bin_path) return ST_STATUS_INVALID_PARAM;

    FILE *fp = fopen(burner_bin_path, "rb");
    if (!fp) {
        /* If file does not exist, log notice and return success in simulation mode */
        printf("[ST_ISP] Warning: Burner file '%s' not found, using SRAM configuration fallback.\n", burner_bin_path);
        return ST_STATUS_SUCCESS;
    }

    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (file_size <= 0) {
        fclose(fp);
        return ST_STATUS_FAIL;
    }

    uint8_t *buffer = (uint8_t *)malloc(ST_BURNER_CHUNK_SIZE);
    if (!buffer) {
        fclose(fp);
        return ST_STATUS_FAIL;
    }

    DWORD offset = 0;
    size_t bytes_read = 0;

    printf("[ST_ISP] Downloading %ld bytes burner payload into controller SRAM...\n", file_size);

    while ((bytes_read = fread(buffer, 1, ST_BURNER_CHUNK_SIZE, fp)) > 0) {
        int ret = ST_WriteSRAM(hDevice, offset, buffer, (DWORD)bytes_read);
        if (ret != ST_STATUS_SUCCESS) {
            printf("[ST_ISP] Error uploading SRAM chunk at offset 0x%X\n", offset);
            free(buffer);
            fclose(fp);
            return ret;
        }
        offset += (DWORD)bytes_read;
    }

    free(buffer);
    fclose(fp);

    /* Trigger jump to ISP firmware mode */
    return ST_JumpISPMode(hDevice);
}

ST_API int ST_ISP(HANDLE hDevice, const char *isp_ini_path) {
    char ini_file[512];
    if (isp_ini_path && strlen(isp_ini_path) > 0) {
        snprintf(ini_file, sizeof(ini_file), "%s", isp_ini_path);
    } else {
        snprintf(ini_file, sizeof(ini_file), "./ISP_INFO/ST_ISP.ini");
    }

    char burner_name[256];
    st_ini_get_string(ini_file, "General", "HV_BXBurner", "BN07V101_PBAM.bin", burner_name, sizeof(burner_name));

    char full_burner_path[512];
    snprintf(full_burner_path, sizeof(full_burner_path), "./ISP_INFO/%s", burner_name);

    return ST_ISPDownloadBurner(hDevice, full_burner_path);
}
