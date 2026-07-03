/*
 * RVV adapter for h2v2_downsample
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdio>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

extern void jsimd_h2v2_downsample_rvv(JDIMENSION image_width,
                                      int max_v_samp_factor,
                                      JDIMENSION v_samp_factor,
                                      JDIMENSION width_in_blocks,
                                      JSAMPARRAY input_data,
                                      JSAMPARRAY output_data);

extern "C" void h2v2_downsample(unsigned int image_width, int max_v_samp_factor,
                                unsigned int v_samp_factor, unsigned int width_in_blocks,
                                unsigned char **input_data, unsigned char **output_data)
{
    jsimd_h2v2_downsample_rvv((JDIMENSION)image_width,
                              max_v_samp_factor,
                              (JDIMENSION)v_samp_factor,
                              (JDIMENSION)width_in_blocks,
                              (JSAMPARRAY)input_data,
                              (JSAMPARRAY)output_data);
}
