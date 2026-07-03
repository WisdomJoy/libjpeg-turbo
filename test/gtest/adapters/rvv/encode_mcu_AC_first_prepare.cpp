/*
 * RVV adapter for encode_mcu_AC_first_prepare
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

typedef short JCOEF;
typedef unsigned short UJCOEF;

// RVV function signature matches other SIMD implementations (Neon)
extern void jsimd_encode_mcu_AC_first_prepare_rvv(const JCOEF *block,
                                                   const int *jpeg_natural_order_start,
                                                   int Sl, int Al,
                                                   UJCOEF *values, size_t *zerobits);

extern "C" void encode_mcu_AC_first_prepare(const JCOEF *block,
                                           const int *jpeg_natural_order_start,
                                           int Sl, int Al,
                                           UJCOEF *values, size_t *bits)
{
    jsimd_encode_mcu_AC_first_prepare_rvv(block, jpeg_natural_order_start, Sl, Al, values, bits);
}
