/*
 * RVV adapter for rgb_gray_convert
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdio>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

extern void jsimd_rgb_gray_convert_rvv(JDIMENSION img_width, JSAMPARRAY input_buf,
                                        JSAMPIMAGE output_buf, JDIMENSION output_row, int num_rows);

extern "C" void rgb_gray_convert(unsigned int image_width, unsigned char **input_buf,
                                 unsigned char ***output_buf, unsigned int output_row, int num_rows)
{
    jsimd_rgb_gray_convert_rvv((JDIMENSION)image_width,
                               (JSAMPARRAY)input_buf,
                               (JSAMPIMAGE)output_buf,
                               (JDIMENSION)output_row,
                               num_rows);
}
