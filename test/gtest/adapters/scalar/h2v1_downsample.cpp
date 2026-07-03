/*
 * Scalar adapter for h2v1_downsample
 * Extracted from libjpeg-turbo src/jcsample.c
 * 
 * This adapter provides a standalone scalar implementation that matches
 * the test file's expected function signature.
 */

#include <stdint.h>
#include <stdlib.h>

// Type definitions matching libjpeg-turbo
typedef unsigned char JSAMPLE;
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef unsigned int JDIMENSION;

#define DCTSIZE 8

/*
 * Expand a component horizontally from width input_cols to width output_cols,
 * by duplicating the rightmost samples.
 * Extracted from simd/rvv/jcsample.h
 */
static void expand_right_edge(JSAMPARRAY image_data, int num_rows, 
                             JDIMENSION input_cols, JDIMENSION output_cols)
{
    JSAMPROW ptr;
    JSAMPLE pixval;
    int count;
    int row;
    int numcols = (int)(output_cols - input_cols);

    if (numcols > 0) {
        for (row = 0; row < num_rows; row++) {
            ptr = image_data[row] + input_cols;
            pixval = ptr[-1];
            for (count = numcols; count > 0; count--)
                *ptr++ = pixval;
        }
    }
}

/*
 * Downsample pixel values with 2:1 horizontal and 1:1 vertical ratio.
 * Scalar implementation extracted from src/jcsample.c::h2v1_downsample()
 * 
 * A note about the "bias" calculations: when rounding fractional values to
 * integer, we do not want to always round 0.5 up to the next integer.
 * If we did that, we'd introduce a noticeable bias towards larger values.
 * Instead, this code is arranged so that 0.5 will be rounded up or down at
 * alternate pixel locations (a simple ordered dither pattern).
 */
extern "C" void h2v1_downsample(unsigned int image_width, int max_v_samp_factor,
                                unsigned int v_samp_factor, unsigned int width_in_blocks,
                                unsigned char **input_data, unsigned char **output_data)
{
    int outrow;
    JDIMENSION outcol;
    int data_unit = DCTSIZE;  // For lossy mode, data_unit = DCTSIZE (8)
    JDIMENSION output_cols = width_in_blocks * data_unit;
    JSAMPROW inptr, outptr;
    int bias;

    /* Expand input data enough to let all the output samples be generated
     * by the standard loop.  Special-casing padded output would be more
     * efficient.
     */
    expand_right_edge((JSAMPARRAY)input_data, max_v_samp_factor, 
                     (JDIMENSION)image_width, output_cols * 2);

    for (outrow = 0; outrow < (int)v_samp_factor; outrow++) {
        outptr = (JSAMPROW)output_data[outrow];
        inptr = (JSAMPROW)input_data[outrow];
        bias = 0;                   /* bias = 0,1,0,1,... for successive samples */
        for (outcol = 0; outcol < output_cols; outcol++) {
            *outptr++ = (JSAMPLE)((inptr[0] + inptr[1] + bias) >> 1);
            bias ^= 1;                /* 0=>1, 1=>0 */
            inptr += 2;
        }
    }
}
