#ifndef SORT_INI_H
#define SORT_INI_H

#include "sort_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Get string value from an INI configuration file
 * 
 * @param filename Path to INI file
 * @param section Target section name (e.g. "Sorting", "General")
 * @param key Target key name (e.g. "STPreformat", "MPProgram")
 * @param default_val Fallback value if section/key is not found
 * @param out_buf Output buffer for string result
 * @param max_len Size of output buffer
 * @return Number of characters written to out_buf
 */
SORT_API int sort_ini_get_string(const char *filename, const char *section, const char *key, const char *default_val, char *out_buf, int max_len);

/**
 * @brief Get integer value from an INI configuration file
 * 
 * @param filename Path to INI file
 * @param section Target section name
 * @param key Target key name
 * @param default_val Fallback value if section/key is not found
 * @return Parsed integer value or default_val
 */
SORT_API int sort_ini_get_int(const char *filename, const char *section, const char *key, int default_val);

#ifdef __cplusplus
}
#endif

#endif /* SORT_INI_H */
