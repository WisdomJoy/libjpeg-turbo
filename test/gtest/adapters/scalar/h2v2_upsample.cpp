/*
 * Scalar adapter for h2v2_upsample
 * Extracted from libjpeg-turbo src/jdsample.c
 */

#include <stdint.h>
#include <string.h>

typedef unsigned char JSAMPLE;
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef unsigned int JDIMENSION;

static void jcopy_sample_rows(JSAMPARRAY src, int src_row, JSAMPARRAY dst, int dst_row, int num_rows, JDIMENSION num_cols) {
    for (int i = 0; i < num_rows; i++) {
        memcpy(dst[dst_row + i], src[src_row + i], num_cols * sizeof(JSAMPLE));
    }
}

extern "C" void h2v2_upsample(int max_v_samp_factor,
                              JDIMENSION output_width,
                              JSAMPARRAY input_data,
                              JSAMPARRAY *output_data_ptr)
{
    JSAMPARRAY output_data = *output_data_ptr;
    JSAMPROW inptr, outptr;
    JSAMPLE invalue;
    JSAMPROW outend;
    int inrow, outrow;
    
    inrow = outrow = 0;
    while (outrow < max_v_samp_factor) {
        inptr = input_data[inrow];
        outptr = output_data[outrow];
        outend = outptr + output_width;
        while (outptr < outend) {
            invalue = *inptr++;
            *outptr++ = invalue;
            *outptr++ = invalue;
        }
        jcopy_sample_rows(output_data, outrow, output_data, outrow + 1, 1, output_width);
        inrow++;
        outrow += 2;
    }
}
