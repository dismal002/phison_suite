/**
 * @file mpall_dll.h
 * @brief Master Aggregate C/C++ Header for Phison MPALL / STTOOL Linux Engine
 * 
 * Ported from legacy Windows DLL (STTOOL / MPALL engine) for native Linux production flashing equipment.
 */

#ifndef MPALL_DLL_H
#define MPALL_DLL_H

#include "mpall_types.h"
#include "mp_cnt_command.h"
#include "mp_controller.h"
#include "mp_security.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MPALL_ENGINE_VERSION_MAJOR 3
#define MPALL_ENGINE_VERSION_MINOR 81
#define MPALL_ENGINE_VERSION_PATCH 12
#define MPALL_ENGINE_VERSION_STR   "3.81.12-Linux"

/**
 * @brief Global engine initialization function
 */
mp_status_t mpall_engine_init(void);

/**
 * @brief Global engine cleanup function
 */
void mpall_engine_cleanup(void);

/**
 * @brief Get engine version string
 */
const char* mpall_engine_get_version(void);

#ifdef __cplusplus
}
#endif

#endif /* MPALL_DLL_H */
