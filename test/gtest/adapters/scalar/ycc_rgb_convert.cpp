/*
 * Scalar adapter for ycc_rgb_convert
 * Extracted from libjpeg-turbo src/jdcolext.c
 */

#include <stdint.h>

typedef unsigned char JSAMPLE;
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef JSAMPARRAY *JSAMPIMAGE;
typedef unsigned int JDIMENSION;
typedef long JLONG;
typedef int INT32;

#define RGB_RED         0
#define RGB_GREEN       1
#define RGB_BLUE        2
#define RGB_PIXELSIZE   3
#define SCALEBITS       16
#define MAXJSAMPLE      255
#define CENTERJSAMPLE   128
#define RANGE_MASK      (2 * MAXJSAMPLE + 1)

#define FIX(x)          ((JLONG)((x) * (1L << SCALEBITS) + 0.5))
#define RIGHT_SHIFT(x, n)  ((x) >> (n))

// Simple lookup tables for YCbCr->RGB conversion
static int Cr_r_tab[256];
static int Cb_b_tab[256];
static JLONG Cr_g_tab[256];
static JLONG Cb_g_tab[256];
static JSAMPLE range_limit_table[RANGE_MASK + 2];

static void init_ycc_rgb_tables() {
    static int initialized = 0;
    if (initialized) return;
    initialized = 1;
    
    // Initialize Cr->R, Cb->B tables
    for (int i = 0; i <= 255; i++) {
        Cr_r_tab[i] = (int)RIGHT_SHIFT(FIX(1.40200) * (i - CENTERJSAMPLE), SCALEBITS);
        Cb_b_tab[i] = (int)RIGHT_SHIFT(FIX(1.77200) * (i - CENTERJSAMPLE), SCALEBITS);
        Cr_g_tab[i] = (-FIX(0.71414)) * (i - CENTERJSAMPLE);
        Cb_g_tab[i] = (-FIX(0.34414)) * (i - CENTERJSAMPLE);
    }
    
    // Initialize range limit table
    for (int i = 0; i < CENTERJSAMPLE; i++) {
        range_limit_table[i] = 0;
    }
    for (int i = CENTERJSAMPLE; i <= CENTERJSAMPLE + MAXJSAMPLE; i++) {
        range_limit_table[i] = (JSAMPLE)(i - CENTERJSAMPLE);
    }
    for (int i = CENTERJSAMPLE + MAXJSAMPLE + 1; i < RANGE_MASK + 2; i++) {
        range_limit_table[i] = MAXJSAMPLE;
    }
}

extern "C" void ycc_rgb_convert(unsigned int output_width, unsigned char ***input_buf,
                                unsigned int input_row, unsigned char **output_buf, int num_rows)
{
    init_ycc_rgb_tables();
    
    JSAMPLE *range_limit = range_limit_table + CENTERJSAMPLE;
    int *Crrtab = Cr_r_tab;
    int *Cbbtab = Cb_b_tab;
    JLONG *Crgtab = Cr_g_tab;
    JLONG *Cbgtab = Cb_g_tab;
    JDIMENSION num_cols = (JDIMENSION)output_width;
    int y, cb, cr;
    
    while (--num_rows >= 0) {
        JSAMPROW inptr0 = (JSAMPROW)input_buf[0][input_row];
        JSAMPROW inptr1 = (JSAMPROW)input_buf[1][input_row];
        JSAMPROW inptr2 = (JSAMPROW)input_buf[2][input_row];
        input_row++;
        JSAMPROW outptr = (JSAMPROW)*output_buf++;
        
        for (JDIMENSION col = 0; col < num_cols; col++) {
            y  = inptr0[col];
            cb = inptr1[col];
            cr = inptr2[col];
            
            outptr[RGB_RED] = range_limit[y + Crrtab[cr]];
            outptr[RGB_GREEN] = range_limit[y + (int)RIGHT_SHIFT(Cbgtab[cb] + Crgtab[cr], SCALEBITS)];
            outptr[RGB_BLUE] = range_limit[y + Cbbtab[cb]];
            outptr += RGB_PIXELSIZE;
        }
    }
}
