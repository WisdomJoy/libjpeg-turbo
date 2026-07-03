/*
 * RVV adapter for idct_islow
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdio>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

typedef short JCOEF;
typedef JCOEF *JCOEFPTR;
typedef unsigned char JSAMPLE;
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef unsigned int JDIMENSION;

// Note: RVV function does not take sample_range_limit parameter
// Range limiting is done internally using vector operations
extern void jsimd_idct_islow_rvv(void *dct_table, JCOEFPTR coef_block,
                                  JSAMPARRAY output_buf, JDIMENSION output_col);

extern "C" void idct_islow(short *quantptr, JCOEFPTR coef_block, JSAMPARRAY output_buf,
                           JDIMENSION output_col, JSAMPROW sample_range_limit)
{
    // RVV implementation handles range limiting internally, so we ignore sample_range_limit
    (void)sample_range_limit;  // Suppress unused parameter warning
    jsimd_idct_islow_rvv(quantptr, coef_block, output_buf, output_col);
}
