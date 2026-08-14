/**
 * @file mpall_dll.c
 * @brief Master DLL Entry Point & Initialization for Phison MPALL Linux Engine
 */

#include "mpall_dll.h"
#include <stdio.h>

static bool g_engine_initialized = false;

mp_status_t mpall_engine_init(void)
{
    if (g_engine_initialized) {
        return MP_STATUS_SUCCESS;
    }

    g_engine_initialized = true;
    return MP_STATUS_SUCCESS;
}

void mpall_engine_cleanup(void)
{
    g_engine_initialized = false;
}

const char* mpall_engine_get_version(void)
{
    return MPALL_ENGINE_VERSION_STR;
}
