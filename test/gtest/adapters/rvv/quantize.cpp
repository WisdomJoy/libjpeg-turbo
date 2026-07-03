/*
 * RVV adapter for quantize
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

typedef short DCTELEM;
typedef short JCOEF;
typedef JCOEF *JCOEFPTR;

extern void jsimd_quantize_rvv(JCOEFPTR coef_block, DCTELEM *divisors, DCTELEM *workspace);

extern "C" void quantize(JCOEFPTR coef_block, DCTELEM *divisors, DCTELEM *workspace)
{
    jsimd_quantize_rvv(coef_block, divisors, workspace);
}
