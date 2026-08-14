/**
 * @file mass_security.c
 * @brief Implementation of Security Partition & Hidden Area Management
 */

#include "mass_security.h"
#include "mass_cnt_command.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

mass_status_t mass_dev_do_write_hidden_security_area(int fd, const mass_security_param_t *sec_params)
{
    if (fd < 0 || !sec_params) return MASS_STATUS_INVALID_PARAM;

    uint8_t payload[512];
    memset(payload, 0, sizeof(payload));

    memcpy(&payload[0], &sec_params->security_area_size, sizeof(uint32_t));
    memcpy(&payload[4], sec_params->password_hash, 32);
    payload[36] = sec_params->enable_hidden_zone;
    memcpy(&payload[37], &sec_params->hidden_zone_lba, sizeof(uint32_t));

    return sort_direct_one_block_write(fd, sec_params->hidden_zone_lba, payload, sizeof(payload));
}

mass_status_t mass_dev_read_hidden_security_area(int fd, uint32_t start_lba, uint8_t *buffer, uint32_t length)
{
    if (fd < 0 || !buffer || length == 0) return MASS_STATUS_INVALID_PARAM;
    return sort_direct_one_block_read(fd, start_lba, buffer, length);
}

mass_status_t mass_dev_do_write_start_info(int fd, const uint8_t *start_info, uint32_t length)
{
    if (fd < 0 || !start_info || length == 0) return MASS_STATUS_INVALID_PARAM;
    return sort_direct_page_write(fd, 0, 0, start_info, length);
}
