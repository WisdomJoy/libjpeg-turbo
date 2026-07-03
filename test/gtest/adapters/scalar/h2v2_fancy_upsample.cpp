/*
 * Scalar adapter for h2v2_fancy_upsample
 * Extracted from libjpeg-turbo src/jdsample.c
 */

#include <stdint.h>

typedef unsigned char JSAMPLE;
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef unsigned int JDIMENSION;

extern "C" void h2v2_fancy_upsample(int v_samp_factor,
                                    JDIMENSION downsampled_width,
                                    JSAMPARRAY input_data,
                                    JSAMPARRAY *output_data_ptr)
{
    JSAMPARRAY output_data = *output_data_ptr;
    JSAMPROW inptr0, inptr1, outptr;
    int thiscolsum, lastcolsum, nextcolsum;
    JDIMENSION colctr;
    int inrow, outrow, v;
    
    // Note: The parameter name is v_samp_factor, but its semantic meaning differs:
    // - In test context: it represents output row count (max_v_samp_factor)
    //   (test allocates v_samp_factor*2 rows but passes v_samp_factor, 
    //    expecting it to be treated as output rows)
    // - In perf context: parameter is explicitly max_v_samp_factor (output rows)
    // - In libjpeg-turbo source: uses max_v_samp_factor (output row count)
    // For h2v2: each input row produces 2 output rows
    // The loop continues until we've produced the required output rows
    inrow = outrow = 0;
    while (outrow < v_samp_factor) {
        for (v = 0; v < 2; v++) {
            inptr0 = input_data[inrow];
            if (v == 0) {
                inptr1 = input_data[inrow - 1];
            } else {
                inptr1 = input_data[inrow + 1];
            }
            outptr = output_data[outrow++];
            
            // Special case for first column
            thiscolsum = (*inptr0++) * 3 + (*inptr1++);
            nextcolsum = (*inptr0++) * 3 + (*inptr1++);
            *outptr++ = (JSAMPLE)((thiscolsum * 4 + 8) >> 4);
            *outptr++ = (JSAMPLE)((thiscolsum * 3 + nextcolsum + 7) >> 4);
            lastcolsum = thiscolsum;
            thiscolsum = nextcolsum;
            
            for (colctr = downsampled_width - 2; colctr > 0; colctr--) {
                nextcolsum = (*inptr0++) * 3 + (*inptr1++);
                *outptr++ = (JSAMPLE)((thiscolsum * 3 + lastcolsum + 8) >> 4);
                *outptr++ = (JSAMPLE)((thiscolsum * 3 + nextcolsum + 7) >> 4);
                lastcolsum = thiscolsum;
                thiscolsum = nextcolsum;
            }
            
            // Special case for last column
            *outptr++ = (JSAMPLE)((thiscolsum * 3 + lastcolsum + 8) >> 4);
            *outptr++ = (JSAMPLE)((thiscolsum * 4 + 7) >> 4);
        }
        inrow++;
    }
}
