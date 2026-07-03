/*
 * RVV adapter for ycc_rgb_convert
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdio>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

extern void jsimd_ycc_rgb_convert_rvv(JDIMENSION out_width, JSAMPIMAGE input_buf,
                                       JDIMENSION input_row, JSAMPARRAY output_buf, int num_rows);

extern "C" void ycc_rgb_convert(unsigned int output_width, unsigned char ***input_buf,
                                unsigned int input_row, unsigned char **output_buf, int num_rows)
{
    jsimd_ycc_rgb_convert_rvv((JDIMENSION)output_width,
                              (JSAMPIMAGE)input_buf,
                              (JDIMENSION)input_row,
                              (JSAMPARRAY)output_buf,
                              num_rows);
}
