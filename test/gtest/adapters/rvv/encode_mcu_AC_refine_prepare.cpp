/*
 * RVV adapter for encode_mcu_AC_refine_prepare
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
extern int jsimd_encode_mcu_AC_refine_prepare_rvv(const JCOEF *block,
                                                   const int *jpeg_natural_order_start,
                                                   int Sl, int Al,
                                                   UJCOEF *absvalues, size_t *bits);

extern "C" int encode_mcu_AC_refine_prepare(const JCOEF *block,
                                           const int *jpeg_natural_order_start,
                                           int Sl, int Al,
                                           UJCOEF *absvalues, size_t *bits)
{
    return jsimd_encode_mcu_AC_refine_prepare_rvv(block, jpeg_natural_order_start, Sl, Al, absvalues, bits);
}
