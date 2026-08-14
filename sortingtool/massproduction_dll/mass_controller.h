/**
 * @file mass_controller.h
 * @brief Base Controller Flashing Engine & Formatting Functions (CBaseController Interface)
 */

#ifndef MASS_CONTROLLER_H
#define MASS_CONTROLLER_H

#include "massproduction_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize base controller configuration state
 */
mass_status_t mass_controller_init(mass_device_info_t *dev_info);

/**
 * @brief Execute full drive preformat procedure (CBaseController::DoPreformat)
 */
mass_status_t mass_do_preformat(int fd, const mass_preformat_param_t *params);

/**
 * @brief Start preformatting routine (CBaseController::startPreformat)
 */
mass_status_t mass_start_preformat(int fd, uint8_t preformat_mode);

/**
 * @brief Count spare available blocks before/after preformat (CBaseController::countSparePreformat)
 */
mass_status_t mass_count_spare_preformat(int fd, uint32_t *spare_count);

/**
 * @brief Execute Step F1 Low-Level Parameter Programming (CBaseController::DoF1)
 */
mass_status_t mass_do_f1(int fd, const mass_infoblock_param_t *infoblock);

/**
 * @brief Execute Step F2 Information Block Update (CBaseController::F2_ChangeInfoBlk)
 */
mass_status_t mass_f2_change_info_blk(int fd, uint32_t mode, const uint8_t *info_data, uint32_t length);

/**
 * @brief Modify InfoBlock Mode & Area Allocation Size (CBaseController::ChangeInfoBlkModeSize)
 */
mass_status_t mass_change_info_blk_mode_size(int fd, uint8_t mode, uint32_t size);

/**
 * @brief Commit device configuration and firmware parameters to InfoBlock (CBaseController::DevDoWriteInfo)
 */
mass_status_t mass_dev_do_write_info(int fd, const mass_infoblock_param_t *info);

/**
 * @brief Calculate optimal sector alignment for partition cluster boundaries (CBaseController::CalculateAligmentSize)
 */
mass_status_t mass_calculate_alignment_size(uint32_t total_sectors, uint32_t cluster_size, uint32_t *aligned_sectors);

/**
 * @brief Determine optimal cluster size based on total flash disk capacity (CBaseController::GetAlignmentClusterSize)
 */
mass_status_t mass_get_alignment_cluster_size(uint64_t total_capacity_bytes, uint32_t *cluster_size);

/**
 * @brief Construct raw FAT12 file system structure in memory (CBaseController::buildFAT12)
 */
mass_status_t mass_build_fat12(uint8_t *buffer, const mass_fat_param_t *fat_params);

/**
 * @brief Construct raw FAT16 file system structure in memory (CBaseController::buildFAT16)
 */
mass_status_t mass_build_fat16(uint8_t *buffer, const mass_fat_param_t *fat_params);

/**
 * @brief Construct raw FAT32 file system structure in memory (CBaseController::buildFAT32)
 */
mass_status_t mass_build_fat32(uint8_t *buffer, const mass_fat_param_t *fat_params);

/**
 * @brief Zero out target drive FAT table sectors (CBaseController::Clear_FAT)
 */
mass_status_t mass_clear_fat(int fd, uint32_t start_lba, uint32_t sector_count);

/**
 * @brief Convert raw flash capacity in bytes to sector count (CBaseController::flashsize2secno)
 */
mass_status_t mass_flash_size_to_sec_no(uint64_t flash_bytes, uint32_t *sector_count);

/**
 * @brief Analyze and count good vs bad blocks during sorting (CBaseController::CheckSortingFlash)
 */
mass_status_t mass_check_sorting_flash(int fd, uint32_t *good_blocks, uint32_t *bad_blocks);

/**
 * @brief Write ISO image payload into CD-ROM emulation partition (CBaseController::DevWriteFile2CD)
 */
mass_status_t mass_dev_write_file_to_cd(int fd, const char *iso_path, uint64_t iso_size);

/**
 * @brief Compare written flash image with source verification data (CBaseController::compareImage)
 */
mass_status_t mass_compare_image(int fd, const uint8_t *expected_data, uint32_t length);

/**
 * @brief Adjust ISO image alignment for controller sector sizes (CBaseController::GetImageAdjustSize)
 */
mass_status_t mass_get_image_adjust_size(uint32_t raw_size, uint32_t *adjusted_size);

#ifdef __cplusplus
}
#endif

#endif /* MASS_CONTROLLER_H */
