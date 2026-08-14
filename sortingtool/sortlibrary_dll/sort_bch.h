#ifndef SORT_BCH_H
#define SORT_BCH_H

#include "sort_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* BCH (1023, 278) Codec Parameters for NAND Flash ECC */
#define BCH_1023_278_CODE_LEN     1023
#define BCH_1023_278_DATA_LEN     1024  /* 1KB sector block size */
#define BCH_1023_278_PARITY_LEN   35    /* Parity bytes for 1023/278 */

/**
 * @brief Encode 1024-byte data buffer using BCH(1023, 278) algorithm
 * 
 * @param src Data input buffer (1024 bytes)
 * @param src_len Input length in bytes (1024)
 * @param parity_out Output buffer for generated parity bytes
 * @param parity_len Parity output buffer size
 * @param err_count Pointer to receive bit error count / status
 * @return SORT_STATUS_SUCCESS on success, error code on failure
 */
SORT_API int BCH_1023_278_Encode(const uint8_t *src, uint32_t src_len, uint8_t *parity_out, uint32_t parity_len, int *err_count);

/**
 * @brief Decode & correct errors in 1024-byte data block using BCH(1023, 278) parity
 * 
 * @param data_in_out Data buffer to be corrected in-place
 * @param data_len Length of data buffer (1024 bytes)
 * @param parity Parity bytes associated with data block
 * @param parity_len Parity length (35 bytes)
 * @param syndrome Work buffer for syndrome calculation
 * @param max_bits Maximum bits correctable by BCH algorithm
 * @param out_corrected_bits Receives count of corrected bit flips (-1 if uncorrectable)
 * @return SORT_STATUS_SUCCESS if clean or corrected, SORT_STATUS_ECC_FAIL if uncorrectable
 */
SORT_API int BCH_1023_278_Decode(uint8_t *data_in_out, uint32_t data_len, const uint8_t *parity, uint32_t parity_len, uint32_t *syndrome, uint32_t max_bits, int *out_corrected_bits);

#ifdef __cplusplus
}
#endif

#endif /* SORT_BCH_H */
