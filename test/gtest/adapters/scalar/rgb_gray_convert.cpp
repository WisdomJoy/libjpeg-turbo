/*
 * Scalar adapter for rgb_gray_convert
 * Extracted from libjpeg-turbo src/jccolext.c
 */

#include <stdint.h>

typedef unsigned char JSAMPLE;
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef JSAMPARRAY *JSAMPIMAGE;
typedef unsigned int JDIMENSION;
typedef long JLONG;

#define RGB_RED         0
#define RGB_GREEN       1
#define RGB_BLUE        2
#define RGB_PIXELSIZE   3
#define SCALEBITS       16
#define R_Y_OFF         0
#define G_Y_OFF         256
#define B_Y_OFF         512

#define FIX(x)          ((JLONG)((x) * (1L << SCALEBITS) + 0.5))

static JLONG rgb_ycc_table[8 * 256];

static void init_rgb_ycc_table() {
    static int initialized = 0;
    if (initialized) return;
    initialized = 1;
    
    for (int i = 0; i <= 255; i++) {
        rgb_ycc_table[i + R_Y_OFF] = FIX(0.29900) * i;
        rgb_ycc_table[i + G_Y_OFF] = FIX(0.58700) * i;
        rgb_ycc_table[i + B_Y_OFF] = FIX(0.11400) * i;
    }
}

extern "C" void rgb_gray_convert(unsigned int image_width, unsigned char **input_buf,
                                 unsigned char ***output_buf, unsigned int output_row, int num_rows)
{
    init_rgb_ycc_table();
    
    JLONG *ctab = rgb_ycc_table;
    JDIMENSION num_cols = (JDIMENSION)image_width;
    int r, g, b;
    
    while (--num_rows >= 0) {
        JSAMPROW inptr = (JSAMPROW)*input_buf++;
        JSAMPROW outptr = (JSAMPROW)output_buf[0][output_row];
        output_row++;
        
        for (JDIMENSION col = 0; col < num_cols; col++) {
            r = inptr[RGB_RED];
            g = inptr[RGB_GREEN];
            b = inptr[RGB_BLUE];
            inptr += RGB_PIXELSIZE;
            
            outptr[col] = (JSAMPLE)((ctab[r + R_Y_OFF] + ctab[g + G_Y_OFF] +
                                    ctab[b + B_Y_OFF]) >> SCALEBITS);
        }
    }
}
