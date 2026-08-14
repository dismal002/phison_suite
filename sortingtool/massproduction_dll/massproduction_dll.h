/**
 * @file massproduction_dll.h
 * @brief Master Aggregate C/C++ Header for Phison Mass Production Linux Engine
 */

#ifndef MASSPRODUCTION_DLL_H
#define MASSPRODUCTION_DLL_H

#include "massproduction_types.h"
#include "mass_cnt_command.h"
#include "mass_controller.h"
#include "mass_security.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MASSPRODUCTION_ENGINE_VERSION_MAJOR 3
#define MASSPRODUCTION_ENGINE_VERSION_MINOR 81
#define MASSPRODUCTION_ENGINE_VERSION_PATCH 12
#define MASSPRODUCTION_ENGINE_VERSION_STR   "3.81.12-Linux"

/**
 * @brief Global engine initialization function
 */
mass_status_t massproduction_engine_init(void);

/**
 * @brief Global engine cleanup function
 */
void massproduction_engine_cleanup(void);

/**
 * @brief Get engine version string
 */
const char* massproduction_engine_get_version(void);

#ifdef __cplusplus
}
#endif

#endif /* MASSPRODUCTION_DLL_H */
