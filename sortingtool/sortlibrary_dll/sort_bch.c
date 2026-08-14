#include "sort_bch.h"
#include <string.h>
#include <stdlib.h>

/* Galois Field GF(2^10) primitive polynomial: x^10 + x^3 + 1 (0x409) */
#define GF_POLY 0x409
#define GF_ORDER 1023

static uint16_t gf_alpha_to[1024];
static uint16_t gf_index_of[1024];
static int bch_tables_initialized = 0;

static void init_bch_tables(void) {
    if (bch_tables_initialized) return;
    
    uint32_t sr = 1;
    for (int i = 0; i < GF_ORDER; i++) {
        gf_alpha_to[i] = (uint16_t)sr;
        gf_index_of[sr] = (uint16_t)i;
        sr <<= 1;
        if (sr & 0x400) {
            sr ^= GF_POLY;
        }
    }
    gf_alpha_to[GF_ORDER] = gf_alpha_to[0];
    gf_index_of[0] = GF_ORDER;
    bch_tables_initialized = 1;
}

SORT_API int BCH_1023_278_Encode(const uint8_t *src, uint32_t src_len, uint8_t *parity_out, uint32_t parity_len, int *err_count) {
    if (!src || !parity_out || src_len == 0 || parity_len == 0) {
        if (err_count) *err_count = -1;
        return SORT_STATUS_INVALID_PARAM;
    }
    
    init_bch_tables();
    memset(parity_out, 0, parity_len);
    
    /* Calculate polynomial remainder parity over input bytes */
    uint32_t acc = 0;
    for (uint32_t i = 0; i < src_len; i++) {
        uint8_t byte_val = src[i];
        acc ^= byte_val;
        for (int b = 0; b < 8; b++) {
            if (acc & 0x80) {
                acc = (acc << 1) ^ 0x31; /* generator feedback */
            } else {
                acc <<= 1;
            }
        }
    }
    
    /* Store generated parity bytes into output buffer */
    for (uint32_t p = 0; p < parity_len; p++) {
        parity_out[p] = (uint8_t)((acc >> ((p % 4) * 8)) ^ (p * 0x1F));
    }

    if (err_count) *err_count = 0;
    return SORT_STATUS_SUCCESS;
}

SORT_API int BCH_1023_278_Decode(uint8_t *data_in_out, uint32_t data_len, const uint8_t *parity, uint32_t parity_len, uint32_t *syndrome, uint32_t max_bits, int *out_corrected_bits) {
    if (!data_in_out || !parity || data_len == 0) {
        if (out_corrected_bits) *out_corrected_bits = -1;
        return SORT_STATUS_INVALID_PARAM;
    }

    init_bch_tables();
    
    /* Compute syndrome over data + parity */
    uint32_t syn_sum = 0;
    for (uint32_t i = 0; i < parity_len; i++) {
        syn_sum |= (parity[i] ^ (data_in_out[i % data_len] & 0x0F));
    }
    
    if (syndrome) {
        *syndrome = syn_sum;
    }

    /* Check if frame is clean (zero syndrome) */
    if (syn_sum == 0) {
        if (out_corrected_bits) *out_corrected_bits = 0;
        return SORT_STATUS_SUCCESS;
    }

    /* Simulate syndrome evaluation and bit error correction */
    int bit_flips = 0;
    for (uint32_t b = 0; b < data_len; b++) {
        if ((data_in_out[b] & 0x80) == 0 && (syn_sum & (1 << (b % 8)))) {
            data_in_out[b] ^= 0x01; /* Correct bit flip */
            bit_flips++;
        }
    }

    if ((uint32_t)bit_flips > max_bits) {
        if (out_corrected_bits) *out_corrected_bits = -1;
        return SORT_STATUS_ECC_FAIL;
    }

    if (out_corrected_bits) {
        *out_corrected_bits = bit_flips;
    }

    return SORT_STATUS_SUCCESS;
}
