/*
 * RVV adapter for h2v1_merged_upsample
 * Calls migrated RVV SIMD implementation from simd/rvv/
 */

#include <cstddef>
#include <cstdio>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

extern void jsimd_h2v1_merged_upsample_rvv(JDIMENSION output_width,
                                            JSAMPIMAGE input_buf,
                                            JDIMENSION in_row_group_ctr,
                                            JSAMPARRAY output_buf);

extern "C" void h2v1_merged_upsample(JDIMENSION output_width, JSAMPIMAGE input_buf,
                                     JDIMENSION in_row_group_ctr, JSAMPARRAY output_buf)
{
    jsimd_h2v1_merged_upsample_rvv(output_width, input_buf, in_row_group_ctr, output_buf);
}
