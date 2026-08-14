/**
 * @file mp_controller.h
 * @brief Base Controller Flashing Engine & Formatting Functions (CBaseController Interface)
 */

#ifndef MP_CONTROLLER_H
#define MP_CONTROLLER_H

#include "mpall_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize base controller configuration state
 */
mp_status_t mp_controller_init(mp_device_info_t *dev_info);

/**
 * @brief Execute full drive preformat procedure (CBaseController::DoPreformat)
 */
mp_status_t mp_do_preformat(int fd, const mp_preformat_param_t *params);

/**
 * @brief Start preformatting routine (CBaseController::startPreformat)
 */
mp_status_t mp_start_preformat(int fd, uint8_t preformat_mode);

/**
 * @brief Count spare available blocks before/after preformat (CBaseController::countSparePreformat)
 */
mp_status_t mp_count_spare_preformat(int fd, uint32_t *spare_count);

/**
 * @brief Execute Step F1 Low-Level Parameter Programming (CBaseController::DoF1)
 */
mp_status_t mp_do_f1(int fd, const mp_infoblock_param_t *infoblock);

/**
 * @brief Execute Step F2 Information Block Update (CBaseController::F2_ChangeInfoBlk)
 */
mp_status_t mp_f2_change_info_blk(int fd, uint32_t mode, const uint8_t *info_data, uint32_t length);

/**
 * @brief Modify InfoBlock Mode & Area Allocation Size (CBaseController::ChangeInfoBlkModeSize)
 */
mp_status_t mp_change_info_blk_mode_size(int fd, uint8_t mode, uint32_t size);

/**
 * @brief Commit device configuration and firmware parameters to InfoBlock (CBaseController::DevDoWriteInfo)
 */
mp_status_t mp_dev_do_write_info(int fd, const mp_infoblock_param_t *info);

/**
 * @brief Calculate optimal sector alignment for partition cluster boundaries (CBaseController::CalculateAligmentSize)
 */
mp_status_t mp_calculate_alignment_size(uint32_t total_sectors, uint32_t cluster_size, uint32_t *aligned_sectors);

/**
 * @brief Determine optimal cluster size based on total flash disk capacity (CBaseController::GetAlignmentClusterSize)
 */
mp_status_t mp_get_alignment_cluster_size(uint64_t total_capacity_bytes, uint32_t *cluster_size);

/**
 * @brief Construct raw FAT12 file system structure in memory (CBaseController::buildFAT12)
 */
mp_status_t mp_build_fat12(uint8_t *buffer, const mp_fat_param_t *fat_params);

/**
 * @brief Construct raw FAT16 file system structure in memory (CBaseController::buildFAT16)
 */
mp_status_t mp_build_fat16(uint8_t *buffer, const mp_fat_param_t *fat_params);

/**
 * @brief Construct raw FAT32 file system structure in memory (CBaseController::buildFAT32)
 */
mp_status_t mp_build_fat32(uint8_t *buffer, const mp_fat_param_t *fat_params);

/**
 * @brief Zero out target drive FAT table sectors (CBaseController::Clear_FAT)
 */
mp_status_t mp_clear_fat(int fd, uint32_t start_lba, uint32_t sector_count);

/**
 * @brief Convert raw flash capacity in bytes to sector count (CBaseController::flashsize2secno)
 */
mp_status_t mp_flash_size_to_sec_no(uint64_t flash_bytes, uint32_t *sector_count);

/**
 * @brief Analyze and count good vs bad blocks during sorting (CBaseController::CheckSortingFlash)
 */
mp_status_t mp_check_sorting_flash(int fd, uint32_t *good_blocks, uint32_t *bad_blocks);

/**
 * @brief Write ISO image payload into CD-ROM emulation partition (CBaseController::DevWriteFile2CD)
 */
mp_status_t mp_dev_write_file_to_cd(int fd, const char *iso_path, uint64_t iso_size);

/**
 * @brief Compare written flash image with source verification data (CBaseController::compareImage)
 */
mp_status_t mp_compare_image(int fd, const uint8_t *expected_data, uint32_t length);

/**
 * @brief Adjust ISO image alignment for controller sector sizes (CBaseController::GetImageAdjustSize)
 */
mp_status_t mp_get_image_adjust_size(uint32_t raw_size, uint32_t *adjusted_size);

#ifdef __cplusplus
}
#endif

#endif /* MP_CONTROLLER_H */
