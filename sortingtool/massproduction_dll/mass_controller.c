/**
 * @file mass_controller.c
 * @brief Implementation of Base Controller Flashing Engine & Preformatting Logic
 */

#include "mass_controller.h"
#include "mass_cnt_command.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

mass_status_t mass_controller_init(mass_device_info_t *dev_info)
{
    if (!dev_info) return MASS_STATUS_INVALID_PARAM;

    memset(dev_info, 0, sizeof(mass_device_info_t));
    dev_info->controller_type = 0x2251; /* PS2251-07 default */
    dev_info->ic_ver = 0x07;
    dev_info->flash_type = 0x01;
    dev_info->channel_count = 1;
    dev_info->ce_count = 1;

    memcpy(dev_info->vid, "13FE", 4);
    memcpy(dev_info->pid, "4300", 4);
    memcpy(dev_info->vendor_string, "Phison  ", 8);
    dev_info->vendor_string[8] = '\0';
    memcpy(dev_info->product_string, "USB DISK 3.0    ", 16);
    dev_info->product_string[16] = '\0';
    memcpy(dev_info->revision_string, "1.00", 4);
    dev_info->revision_string[4] = '\0';

    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_do_preformat(int fd, const mass_preformat_param_t *params)
{
    if (fd < 0 || !params) return MASS_STATUS_INVALID_PARAM;

    mass_status_t status = mass_start_preformat(fd, params->mode);
    if (status != MASS_STATUS_SUCCESS) return status;

    if (params->erase_good_block) {
        status = sort_direct_one_block_erase(fd, 0);
        if (status != MASS_STATUS_SUCCESS) return status;
    }

    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_start_preformat(int fd, uint8_t preformat_mode)
{
    if (fd < 0) return MASS_STATUS_INVALID_PARAM;
    return sort_set_feature(fd, 0x01, (uint32_t)preformat_mode);
}

mass_status_t mass_count_spare_preformat(int fd, uint32_t *spare_count)
{
    if (fd < 0 || !spare_count) return MASS_STATUS_INVALID_PARAM;

    uint8_t buffer[512];
    memset(buffer, 0, sizeof(buffer));

    mass_status_t status = sort_dump_sram(fd, 0x0100, buffer, sizeof(buffer));
    if (status == MASS_STATUS_SUCCESS) {
        *spare_count = (uint32_t)buffer[0] | ((uint32_t)buffer[1] << 8);
    } else {
        *spare_count = 0;
    }
    return status;
}

mass_status_t mass_do_f1(int fd, const mass_infoblock_param_t *infoblock)
{
    if (fd < 0 || !infoblock) return MASS_STATUS_INVALID_PARAM;
    return sort_direct_page_write(fd, infoblock->block_index, infoblock->page_index, infoblock->buffer, 4096);
}

mass_status_t mass_f2_change_info_blk(int fd, uint32_t mode, const uint8_t *info_data, uint32_t length)
{
    if (fd < 0 || !info_data || length == 0) return MASS_STATUS_INVALID_PARAM;

    mass_status_t status = mass_change_info_blk_mode_size(fd, (uint8_t)mode, length);
    if (status != MASS_STATUS_SUCCESS) return status;

    return sort_direct_one_block_write(fd, 1, info_data, length);
}

mass_status_t mass_change_info_blk_mode_size(int fd, uint8_t mode, uint32_t size)
{
    if (fd < 0) return MASS_STATUS_INVALID_PARAM;
    return sort_set_feature(fd, 0x02, (uint32_t)mode | (size << 8));
}

mass_status_t mass_dev_do_write_info(int fd, const mass_infoblock_param_t *info)
{
    if (fd < 0 || !info) return MASS_STATUS_INVALID_PARAM;
    return sort_direct_page_write(fd, info->block_index, info->page_index, info->buffer, info->data_bytes);
}

mass_status_t mass_calculate_alignment_size(uint32_t total_sectors, uint32_t cluster_size, uint32_t *aligned_sectors)
{
    if (!aligned_sectors || cluster_size == 0) return MASS_STATUS_INVALID_PARAM;

    uint32_t remainder = total_sectors % cluster_size;
    if (remainder != 0) {
        *aligned_sectors = total_sectors - remainder;
    } else {
        *aligned_sectors = total_sectors;
    }

    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_get_alignment_cluster_size(uint64_t total_capacity_bytes, uint32_t *cluster_size)
{
    if (!cluster_size) return MASS_STATUS_INVALID_PARAM;

    /* Standards: < 512MB: 4K, < 8GB: 8K, < 32GB: 16K, >= 32GB: 32K */
    if (total_capacity_bytes < (512ULL * 1024 * 1024)) {
        *cluster_size = 8; /* 4 KB in sectors */
    } else if (total_capacity_bytes < (8ULL * 1024 * 1024 * 1024)) {
        *cluster_size = 16; /* 8 KB */
    } else if (total_capacity_bytes < (32ULL * 1024 * 1024 * 1024)) {
        *cluster_size = 32; /* 16 KB */
    } else {
        *cluster_size = 64; /* 32 KB */
    }

    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_build_fat12(uint8_t *buffer, const mass_fat_param_t *fat_params)
{
    if (!buffer || !fat_params) return MASS_STATUS_INVALID_PARAM;

    memset(buffer, 0, 512);

    /* Jump code */
    buffer[0] = 0xEB;
    buffer[1] = 0x3C;
    buffer[2] = 0x90;
    memcpy(&buffer[3], "MSDOS5.0", 8);

    /* MBR parameters for FAT12 */
    buffer[11] = 0x00; buffer[12] = 0x02; /* Bytes per sector = 512 */
    buffer[13] = (uint8_t)fat_params->cluster_size;
    buffer[14] = 0x01; buffer[15] = 0x00; /* Reserved sectors = 1 */
    buffer[16] = 0x02;                    /* FAT copies = 2 */
    buffer[17] = 0xE0; buffer[18] = 0x00; /* Root entries = 224 */
    buffer[19] = (uint8_t)(fat_params->total_sectors & 0xFF);
    buffer[20] = (uint8_t)((fat_params->total_sectors >> 8) & 0xFF);
    buffer[21] = 0xF8;                    /* Media descriptor */
    buffer[22] = 0x09; buffer[23] = 0x00; /* Sectors per FAT = 9 */
    buffer[510] = 0x55;
    buffer[511] = 0xAA;

    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_build_fat16(uint8_t *buffer, const mass_fat_param_t *fat_params)
{
    if (!buffer || !fat_params) return MASS_STATUS_INVALID_PARAM;

    memset(buffer, 0, 512);

    buffer[0] = 0xEB;
    buffer[1] = 0x3C;
    buffer[2] = 0x90;
    memcpy(&buffer[3], "MSDOS5.0", 8);

    buffer[11] = 0x00; buffer[12] = 0x02; /* 512 bytes */
    buffer[13] = (uint8_t)(fat_params->cluster_size ? fat_params->cluster_size : 32);
    buffer[14] = 0x01; buffer[15] = 0x00;
    buffer[16] = 0x02;
    buffer[17] = 0x00; buffer[18] = 0x02; /* Root entries = 512 */
    buffer[21] = 0xF8;
    buffer[22] = 0x00; buffer[23] = 0x01; /* Sectors per FAT */
    buffer[510] = 0x55;
    buffer[511] = 0xAA;

    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_build_fat32(uint8_t *buffer, const mass_fat_param_t *fat_params)
{
    if (!buffer || !fat_params) return MASS_STATUS_INVALID_PARAM;

    memset(buffer, 0, 512);

    buffer[0] = 0xEB;
    buffer[1] = 0x58;
    buffer[2] = 0x90;
    memcpy(&buffer[3], "MSDOS5.0", 8);

    buffer[11] = 0x00; buffer[12] = 0x02; /* 512 bytes */
    buffer[13] = (uint8_t)(fat_params->cluster_size ? fat_params->cluster_size : 64);
    buffer[14] = 0x20; buffer[15] = 0x00; /* Reserved = 32 */
    buffer[16] = 0x02;
    buffer[21] = 0xF8;
    buffer[32] = (uint8_t)(fat_params->total_sectors & 0xFF);
    buffer[33] = (uint8_t)((fat_params->total_sectors >> 8) & 0xFF);
    buffer[34] = (uint8_t)((fat_params->total_sectors >> 16) & 0xFF);
    buffer[35] = (uint8_t)((fat_params->total_sectors >> 24) & 0xFF);
    buffer[510] = 0x55;
    buffer[511] = 0xAA;

    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_clear_fat(int fd, uint32_t start_lba, uint32_t sector_count)
{
    if (fd < 0 || sector_count == 0) return MASS_STATUS_INVALID_PARAM;

    uint8_t zero_buf[512];
    memset(zero_buf, 0, sizeof(zero_buf));

    for (uint32_t i = 0; i < sector_count; i++) {
        mass_status_t status = sort_direct_page_write(fd, start_lba + i, 0, zero_buf, sizeof(zero_buf));
        if (status != MASS_STATUS_SUCCESS) return status;
    }

    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_flash_size_to_sec_no(uint64_t flash_bytes, uint32_t *sector_count)
{
    if (!sector_count) return MASS_STATUS_INVALID_PARAM;
    *sector_count = (uint32_t)(flash_bytes / 512ULL);
    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_check_sorting_flash(int fd, uint32_t *good_blocks, uint32_t *bad_blocks)
{
    if (fd < 0 || !good_blocks || !bad_blocks) return MASS_STATUS_INVALID_PARAM;

    uint8_t sorting_data[64];
    mass_status_t status = nt_fw_sorting30(fd, 0x03, sorting_data);
    if (status == MASS_STATUS_SUCCESS) {
        *good_blocks = (uint32_t)sorting_data[0] | ((uint32_t)sorting_data[1] << 8);
        *bad_blocks  = (uint32_t)sorting_data[2] | ((uint32_t)sorting_data[3] << 8);
    } else {
        *good_blocks = 0;
        *bad_blocks = 0;
    }
    return status;
}

mass_status_t mass_dev_write_file_to_cd(int fd, const char *iso_path, uint64_t iso_size)
{
    if (fd < 0 || !iso_path || iso_size == 0) return MASS_STATUS_INVALID_PARAM;

    int iso_fd = open(iso_path, O_RDONLY);
    if (iso_fd < 0) return MASS_STATUS_ERROR;

    uint8_t chunk[4096];
    ssize_t bytes_read;
    uint32_t block_idx = 0;

    while ((bytes_read = read(iso_fd, chunk, sizeof(chunk))) > 0) {
        mass_status_t status = sort_direct_one_block_write(fd, block_idx++, chunk, (uint32_t)bytes_read);
        if (status != MASS_STATUS_SUCCESS) {
            close(iso_fd);
            return status;
        }
    }

    close(iso_fd);
    return MASS_STATUS_SUCCESS;
}

mass_status_t mass_compare_image(int fd, const uint8_t *expected_data, uint32_t length)
{
    if (fd < 0 || !expected_data || length == 0) return MASS_STATUS_INVALID_PARAM;

    uint8_t *read_buf = (uint8_t *)malloc(length);
    if (!read_buf) return MASS_STATUS_ERROR;

    mass_status_t status = sort_direct_one_block_read(fd, 0, read_buf, length);
    if (status == MASS_STATUS_SUCCESS) {
        if (memcmp(expected_data, read_buf, length) != 0) {
            status = MASS_STATUS_ERROR;
        }
    }

    free(read_buf);
    return status;
}

mass_status_t mass_get_image_adjust_size(uint32_t raw_size, uint32_t *adjusted_size)
{
    if (!adjusted_size) return MASS_STATUS_INVALID_PARAM;
    uint32_t remainder = raw_size % 2048;
    if (remainder != 0) {
        *adjusted_size = raw_size + (2048 - remainder);
    } else {
        *adjusted_size = raw_size;
    }
    return MASS_STATUS_SUCCESS;
}
