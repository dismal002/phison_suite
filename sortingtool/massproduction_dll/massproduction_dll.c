/**
 * @file massproduction_dll.c
 * @brief Master DLL Entry Point & Initialization for Phison Mass Production Linux Engine
 */

#include "massproduction_dll.h"
#include <stdio.h>

static bool g_engine_initialized = false;

mass_status_t massproduction_engine_init(void)
{
    if (g_engine_initialized) {
        return MASS_STATUS_SUCCESS;
    }

    g_engine_initialized = true;
    return MASS_STATUS_SUCCESS;
}

void massproduction_engine_cleanup(void)
{
    g_engine_initialized = false;
}

const char* massproduction_engine_get_version(void)
{
    return MASSPRODUCTION_ENGINE_VERSION_STR;
}
