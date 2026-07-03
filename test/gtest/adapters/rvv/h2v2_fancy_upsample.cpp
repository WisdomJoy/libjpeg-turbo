/*
 * RVV adapter for h2v2_fancy_upsample
 * Calls migrated RVV SIMD implementation from simd/rvv/
 * 
 * Note: Test uses v_samp_factor (input sampling factor), but RVV function 
 * expects max_v_samp_factor (output row count). For h2v2, output rows = input_factor * 2.
 * However, looking at test code, v_samp_factor in test context appears to already 
 * represent output rows (test allocates v_samp_factor*2 rows but passes v_samp_factor).
 * Perf uses max_v_samp_factor directly as output rows.
 * 
 * For compatibility: we accept v_samp_factor and treat it as output row count,
 * matching the test's usage pattern where v_samp_factor = max_v_samp_factor.
 */

#include <cstddef>
#include <cstdio>
#include <cstdint>

extern "C" {
#include "simd/rvv/jsimd_rvv.h"
}

extern void jsimd_h2v2_fancy_upsample_rvv(int max_v_samp_factor,
                                           JDIMENSION downsampled_width,
                                           JSAMPARRAY input_data,
                                           JSAMPARRAY *output_data_ptr);

extern "C" void h2v2_fancy_upsample(int v_samp_factor,
                                    JDIMENSION downsampled_width,
                                    JSAMPARRAY input_data,
                                    JSAMPARRAY *output_data_ptr)
{
    // Based on test code analysis: v_samp_factor in test context represents output rows
    // (test allocates v_samp_factor*2 but passes v_samp_factor, suggesting it's already
    // the output row count in that context). Perf passes max_v_samp_factor directly.
    // RVV function expects max_v_samp_factor (output row count), so we pass it through.
    // The parameter name differs but the semantic value is the same (output rows).
    jsimd_h2v2_fancy_upsample_rvv(v_samp_factor, downsampled_width, input_data, output_data_ptr);
}
