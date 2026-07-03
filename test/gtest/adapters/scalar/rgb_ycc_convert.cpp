/*
 * Scalar adapter for rgb_ycc_convert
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
#define R_CB_OFF        768
#define G_CB_OFF        1024
#define B_CB_OFF        1280
#define R_CR_OFF        1280
#define G_CR_OFF        1536
#define B_CR_OFF        1792

#define FIX(x)          ((JLONG)((x) * (1L << SCALEBITS) + 0.5))

// Simple RGB->YCbCr conversion table initialization
static JLONG rgb_ycc_table[8 * 256];

static void init_rgb_ycc_table() {
    static int initialized = 0;
    if (initialized) return;
    initialized = 1;
    
    for (int i = 0; i <= 255; i++) {
        rgb_ycc_table[i + R_Y_OFF] = FIX(0.29900) * i;
        rgb_ycc_table[i + G_Y_OFF] = FIX(0.58700) * i;
        rgb_ycc_table[i + B_Y_OFF] = FIX(0.11400) * i;
        rgb_ycc_table[i + R_CB_OFF] = (-FIX(0.16874)) * i;
        rgb_ycc_table[i + G_CB_OFF] = (-FIX(0.33126)) * i;
        rgb_ycc_table[i + B_CB_OFF] = FIX(0.50000) * i + ((JLONG)128 << SCALEBITS);
        rgb_ycc_table[i + G_CR_OFF] = (-FIX(0.41869)) * i;
        rgb_ycc_table[i + B_CR_OFF] = (-FIX(0.08131)) * i;
    }
}

extern "C" void rgb_ycc_convert(unsigned int image_width, unsigned char **input_buf,
                                unsigned char ***output_buf, unsigned int output_row, int num_rows)
{
    init_rgb_ycc_table();
    
    JLONG *ctab = rgb_ycc_table;
    JDIMENSION num_cols = (JDIMENSION)image_width;
    int r, g, b;
    
    while (--num_rows >= 0) {
        JSAMPROW inptr = (JSAMPROW)*input_buf++;
        JSAMPROW outptr0 = (JSAMPROW)output_buf[0][output_row];
        JSAMPROW outptr1 = (JSAMPROW)output_buf[1][output_row];
        JSAMPROW outptr2 = (JSAMPROW)output_buf[2][output_row];
        output_row++;
        
        for (JDIMENSION col = 0; col < num_cols; col++) {
            r = inptr[RGB_RED];
            g = inptr[RGB_GREEN];
            b = inptr[RGB_BLUE];
            inptr += RGB_PIXELSIZE;
            
            outptr0[col] = (JSAMPLE)((ctab[r + R_Y_OFF] + ctab[g + G_Y_OFF] +
                                     ctab[b + B_Y_OFF]) >> SCALEBITS);
            outptr1[col] = (JSAMPLE)((ctab[r + R_CB_OFF] + ctab[g + G_CB_OFF] +
                                     ctab[b + B_CB_OFF]) >> SCALEBITS);
            outptr2[col] = (JSAMPLE)((ctab[r + R_CR_OFF] + ctab[g + G_CR_OFF] +
                                     ctab[b + B_CR_OFF]) >> SCALEBITS);
        }
    }
}
