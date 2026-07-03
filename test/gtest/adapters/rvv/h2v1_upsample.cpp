/*
 * RVV adapter for h2v1_upsample
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdio>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

extern void jsimd_h2v1_upsample_rvv(int max_v_samp_factor,
                                     JDIMENSION output_width,
                                     JSAMPARRAY input_data,
                                     JSAMPARRAY *output_data_ptr);

extern "C" void h2v1_upsample(int max_v_samp_factor,
                              JDIMENSION output_width,
                              JSAMPARRAY input_data,
                              JSAMPARRAY *output_data_ptr)
{
    jsimd_h2v1_upsample_rvv(max_v_samp_factor, output_width, input_data, output_data_ptr);
}
