/**
 * @file mp_security.h
 * @brief Security Partition & Hidden Area Management Functions (THiddenSecurityData & COnStart Interface)
 */

#ifndef MP_SECURITY_H
#define MP_SECURITY_H

#include "mpall_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Write hidden security partition data area (THiddenSecurityData::DevDoWriteHiddenSecurityArea)
 */
mp_status_t mp_dev_do_write_hidden_security_area(int fd, const mp_security_param_t *sec_params);

/**
 * @brief Read hidden security partition data payload
 */
mp_status_t mp_dev_read_hidden_security_area(int fd, uint32_t start_lba, uint8_t *buffer, uint32_t length);

/**
 * @brief Write initial drive startup configuration info (COnStart::DevDoWriteInfo)
 */
mp_status_t mp_dev_do_write_start_info(int fd, const uint8_t *start_info, uint32_t length);

#ifdef __cplusplus
}
#endif

#endif /* MP_SECURITY_H */
