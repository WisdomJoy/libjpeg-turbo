/*
 * RVV adapter for fdct_islow
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

typedef short DCTELEM;

extern void jsimd_fdct_islow_rvv(DCTELEM *data);

extern "C" void fdct_islow(DCTELEM *data)
{
    jsimd_fdct_islow_rvv(data);
}
