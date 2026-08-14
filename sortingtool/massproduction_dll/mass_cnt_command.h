/**
 * @file mass_cnt_command.h
 * @brief Vendor SCSI Command Declarations (CNTCommand Interface) for Phison Mass Production / Sorting Tool
 */

#ifndef MASS_CNT_COMMAND_H
#define MASS_CNT_COMMAND_H

#include "massproduction_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Send raw vendor SCSI command to Phison drive node (/dev/sg* or /dev/sd*)
 */
mass_status_t mass_scsi_send_command(int fd, mass_scsi_cmd_t *cmd);

/**
 * @brief Jump controller execution into BootROM mode (CNTCommand::NT_JumpBootCodeByST)
 */
mass_status_t sort_jump_boot_code(int fd, uint8_t boot_mode);

/**
 * @brief Execute Direct Flash Page Write (CNTCommand::ST_DirectPageWrite)
 */
mass_status_t sort_direct_page_write(int fd, uint32_t block_idx, uint32_t page_idx, const uint8_t *data, uint32_t length);

/**
 * @brief Execute Direct Flash Page Read (CNTCommand::ST_DirectPageRead)
 */
mass_status_t sort_direct_page_read(int fd, uint32_t block_idx, uint32_t page_idx, uint8_t *data, uint32_t length);

/**
 * @brief Execute Direct Single Block Write (CNTCommand::ST_DirectOneBlockWrite)
 */
mass_status_t sort_direct_one_block_write(int fd, uint32_t block_idx, const uint8_t *data, uint32_t length);

/**
 * @brief Execute Direct Single Block Read (CNTCommand::ST_DirectOneBlockRead)
 */
mass_status_t sort_direct_one_block_read(int fd, uint32_t block_idx, uint8_t *data, uint32_t length);

/**
 * @brief Execute Direct Single Block Erase (CNTCommand::ST_DirectOneBlockErase)
 */
mass_status_t sort_direct_one_block_erase(int fd, uint32_t block_idx);

/**
 * @brief Skip defective/bad sector during format/test (CNTCommand::ST_SkipSector)
 */
mass_status_t sort_skip_sector(int fd, uint32_t sector_lba);

/**
 * @brief Dump controller SRAM memory contents (CNTCommand::ST_DumpSRAM)
 */
mass_status_t sort_dump_sram(int fd, uint16_t sram_offset, uint8_t *buffer, uint32_t length);

/**
 * @brief Write data payload directly into controller SRAM (CNTCommand::ST_WriteSRAM)
 */
mass_status_t sort_write_sram(int fd, uint16_t sram_offset, const uint8_t *buffer, uint32_t length);

/**
 * @brief Set vendor-defined hardware feature parameter (CNTCommand::ST_SetFeature)
 */
mass_status_t sort_set_feature(int fd, uint8_t feature_id, uint32_t feature_value);

/**
 * @brief Read or write flash ECC retry table configuration (CNTCommand::ST_GetSetRetryTable)
 */
mass_status_t sort_get_set_retry_table(int fd, bool is_write, mass_retry_table_t *table);

/**
 * @brief Mark physical flash block as defective/bad (CNTCommand::ST_MarkBad)
 */
mass_status_t sort_mark_bad(int fd, uint32_t block_idx);

/**
 * @brief Trigger Level 3.0 Firmware Flash Sorting Routine (CNTCommand::NT_FWSorting30)
 */
mass_status_t nt_fw_sorting30(int fd, uint8_t sorting_level, uint8_t *sorting_status);

#ifdef __cplusplus
}
#endif

#endif /* MASS_CNT_COMMAND_H */
