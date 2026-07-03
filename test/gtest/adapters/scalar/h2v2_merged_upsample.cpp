/*
 * Scalar adapter for h2v2_merged_upsample
 * Extracted from libjpeg-turbo src/jdmrgext.c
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
#define MAXJSAMPLE      255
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
    
    for (int i = 0; i <= 255; i++) {
        Cr_r_tab[i] = (int)RIGHT_SHIFT(FIX(1.40200) * (i - 128), SCALEBITS);
        Cb_b_tab[i] = (int)RIGHT_SHIFT(FIX(1.77200) * (i - 128), SCALEBITS);
        Cr_g_tab[i] = (-FIX(0.71414)) * (i - 128);
        Cb_g_tab[i] = (-FIX(0.34414)) * (i - 128);
    }
    
    for (int i = 0; i < 128; i++) {
        range_limit_table[i] = 0;
    }
    for (int i = 128; i <= 128 + MAXJSAMPLE; i++) {
        range_limit_table[i] = (JSAMPLE)(i - 128);
    }
    for (int i = 128 + MAXJSAMPLE + 1; i < RANGE_MASK + 2; i++) {
        range_limit_table[i] = MAXJSAMPLE;
    }
}

extern "C" void h2v2_merged_upsample(JDIMENSION output_width, JSAMPIMAGE input_buf,
                                     JDIMENSION in_row_group_ctr, JSAMPARRAY output_buf)
{
    init_ycc_rgb_tables();
    
    JSAMPLE *range_limit = range_limit_table + 128;
    int *Crrtab = Cr_r_tab;
    int *Cbbtab = Cb_b_tab;
    JLONG *Crgtab = Cr_g_tab;
    JLONG *Cbgtab = Cb_g_tab;
    
    JSAMPROW inptr00 = input_buf[0][in_row_group_ctr * 2];
    JSAMPROW inptr01 = input_buf[0][in_row_group_ctr * 2 + 1];
    JSAMPROW inptr1 = input_buf[1][in_row_group_ctr];
    JSAMPROW inptr2 = input_buf[2][in_row_group_ctr];
    JSAMPROW outptr0 = output_buf[0];
    JSAMPROW outptr1 = output_buf[1];
    
    int y, cred, cgreen, cblue;
    int cb, cr;
    JDIMENSION col;
    
    // Loop for each group of output pixels
    for (col = output_width >> 1; col > 0; col--) {
        cb = *inptr1++;
        cr = *inptr2++;
        cred = Crrtab[cr];
        cgreen = (int)RIGHT_SHIFT(Cbgtab[cb] + Crgtab[cr], SCALEBITS);
        cblue = Cbbtab[cb];
        
        // Fetch 4 Y values and emit 4 pixels
        y = *inptr00++;
        outptr0[RGB_RED] = range_limit[y + cred];
        outptr0[RGB_GREEN] = range_limit[y + cgreen];
        outptr0[RGB_BLUE] = range_limit[y + cblue];
        outptr0 += RGB_PIXELSIZE;
        
        y = *inptr00++;
        outptr0[RGB_RED] = range_limit[y + cred];
        outptr0[RGB_GREEN] = range_limit[y + cgreen];
        outptr0[RGB_BLUE] = range_limit[y + cblue];
        outptr0 += RGB_PIXELSIZE;
        
        y = *inptr01++;
        outptr1[RGB_RED] = range_limit[y + cred];
        outptr1[RGB_GREEN] = range_limit[y + cgreen];
        outptr1[RGB_BLUE] = range_limit[y + cblue];
        outptr1 += RGB_PIXELSIZE;
        
        y = *inptr01++;
        outptr1[RGB_RED] = range_limit[y + cred];
        outptr1[RGB_GREEN] = range_limit[y + cgreen];
        outptr1[RGB_BLUE] = range_limit[y + cblue];
        outptr1 += RGB_PIXELSIZE;
    }
    
    // If image width is odd, do the last output column separately
    if (output_width & 1) {
        cb = *inptr1;
        cr = *inptr2;
        cred = Crrtab[cr];
        cgreen = (int)RIGHT_SHIFT(Cbgtab[cb] + Crgtab[cr], SCALEBITS);
        cblue = Cbbtab[cb];
        
        y = *inptr00;
        outptr0[RGB_RED] = range_limit[y + cred];
        outptr0[RGB_GREEN] = range_limit[y + cgreen];
        outptr0[RGB_BLUE] = range_limit[y + cblue];
        
        y = *inptr01;
        outptr1[RGB_RED] = range_limit[y + cred];
        outptr1[RGB_GREEN] = range_limit[y + cgreen];
        outptr1[RGB_BLUE] = range_limit[y + cblue];
    }
}
