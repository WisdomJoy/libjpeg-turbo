/*
 * RVV adapter for h2v1_downsample
 * Calls migrated RVV SIMD implementation from simd/rvv/
 * 
 * This adapter bridges the test file's expected function signature
 * with the migrated jsimd_h2v1_downsample_rvv function.
 */

// Include necessary C++ standard headers first (required for C++ to include C headers)
#include <cstddef>
#include <cstdio>
#include <cstdint>

// Include all libjpeg headers with extern "C" linkage
// jsimd_rvv.h defines JPEG_INTERNALS and includes jinclude.h and jpeglib.h
// So we just need to include it, but wrap it in extern "C" for C++ compatibility
extern "C" {
// jsimd_rvv.h will handle all the includes, including jpeglib.h which defines
// MULTIPLIER and FAST_FLOAT in jmorecfg.h
#include "simd/rvv/jsimd_rvv.h"
}

// Forward declaration of the migrated RVV function
extern void jsimd_h2v1_downsample_rvv(JDIMENSION image_width,
                                      int max_v_samp_factor,
                                      JDIMENSION v_samp_factor,
                                      JDIMENSION width_in_blocks,
                                      JSAMPARRAY input_data,
                                      JSAMPARRAY output_data);

extern "C" void h2v1_downsample(unsigned int image_width, int max_v_samp_factor,
                                unsigned int v_samp_factor, unsigned int width_in_blocks,
                                unsigned char **input_data, unsigned char **output_data)
{
    // Call the migrated RVV SIMD function from simd/rvv/
    // Type conversion: unsigned int -> JDIMENSION, unsigned char ** -> JSAMPARRAY
    // These types are compatible, so casting is safe
    jsimd_h2v1_downsample_rvv((JDIMENSION)image_width, 
                              max_v_samp_factor,
                              (JDIMENSION)v_samp_factor,
                              (JDIMENSION)width_in_blocks,
                              (JSAMPARRAY)input_data,
                              (JSAMPARRAY)output_data);
}
