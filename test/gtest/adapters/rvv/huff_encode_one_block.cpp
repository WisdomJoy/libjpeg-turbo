/*
 * RVV adapter for huff_encode_one_block
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

typedef short JCOEF;
typedef JCOEF *JCOEFPTR;
typedef unsigned char JOCTET;

/* c_derived_tbl is already defined in jchuff.h (included via jsimd_rvv.h) */

// RVV function signature matches other SIMD implementations (Neon, SSE2)
extern JOCTET *jsimd_huff_encode_one_block_rvv(void *state, JOCTET *buffer, JCOEFPTR block,
                                                int last_dc_val, void *dctbl, void *actbl);

extern "C" size_t huff_encode_one_block(JCOEFPTR block, int last_dc_val,
                                       c_derived_tbl *dctbl, c_derived_tbl *actbl,
                                       JOCTET *output_buffer, size_t output_size)
{
    struct {
        JOCTET *next_output_byte;
        size_t free_in_buffer;
        struct {
            union {
                size_t c;
                size_t simd;
            } put_buffer;
            int free_bits;
        } cur;
    } state;

    state.next_output_byte = output_buffer;
    state.free_in_buffer = output_size;
    state.cur.put_buffer.simd = 0;
    state.cur.free_bits = 64;

    JOCTET *buffer = jsimd_huff_encode_one_block_rvv(&state, output_buffer, block,
                                                      last_dc_val, dctbl, actbl);

    return (buffer && buffer >= output_buffer && buffer < output_buffer + output_size) ?
           (buffer - output_buffer) : 0;
}
