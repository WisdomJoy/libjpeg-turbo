/*
 * Scalar adapter for idct_2x2
 * Extracted from libjpeg-turbo src/jidctred.c
 * 
 * Reduced-size inverse DCT that produces 2x2 output from 8x8 DCT block.
 * This enables efficient image scaling during JPEG decompression.
 */

#include <stdint.h>
#include <stddef.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/*
 * Type definitions
 */
typedef short DCTELEM;
typedef int32_t JLONG;
typedef unsigned char JSAMPLE;
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef short JCOEF;
typedef JCOEF *JCOEFPTR;
typedef unsigned int JDIMENSION;
typedef short ISLOW_MULT_TYPE;

/*
 * DCT size and related constants
 */
#define DCTSIZE  8
#define DCTSIZE2 64

#ifndef BITS_IN_JSAMPLE
#define BITS_IN_JSAMPLE 8   /* use 8 for 8-bit samples, 12 for 12-bit samples */
#endif

/*
 * Scaling constants for fixed-point arithmetic
 */
#define CONST_BITS  13
#define PASS1_BITS  2
#define MAXJSAMPLE  255
#define CENTERJSAMPLE 128
#define RANGE_MASK  (MAXJSAMPLE * 4 + 3)

/*
 * Pre-calculated fixed-point constants for 2x2 IDCT
 */
#define FIX_0_720959822  ((JLONG)5906)    /* FIX(0.720959822) */
#define FIX_0_850430095  ((JLONG)6967)    /* FIX(0.850430095) */
#define FIX_1_272758580  ((JLONG)10426)   /* FIX(1.272758580) */
#define FIX_3_624509785  ((JLONG)29692)   /* FIX(3.624509785) */

/*
 * Bit manipulation macros
 */
#define LEFT_SHIFT(x, shft)   ((x) << (shft))
#define RIGHT_SHIFT(x, shft)  ((x) >> (shft))

/*
 * Descale: divide by 2^n with rounding
 */
#define DESCALE(x, n)  RIGHT_SHIFT((x) + (1L << ((n) - 1)), n)

/*
 * Multiply with 16x16->32 optimization for 8-bit samples
 */
#define MULTIPLY16C16(var, const)  (((int16_t)(var)) * ((int16_t)(const)))
#define MULTIPLY(var, const)  MULTIPLY16C16(var, const)

/*
 * Dequantize a coefficient by multiplying with quantizer
 */
#define DEQUANTIZE(coef, quantval)  (((ISLOW_MULT_TYPE)(coef)) * (quantval))

/*
 * Range limit table for clamping output to 0-255
 * Simplified version - creates table on stack if needed
 */
static JSAMPLE *create_range_limit_table() {
    static JSAMPLE *range_limit_table = nullptr;
    static JSAMPLE *range_limit_original = nullptr;
    
    if (range_limit_table != nullptr) {
        return range_limit_table;
    }
    
    int i;
    range_limit_original = (JSAMPLE *)malloc((5 * (MAXJSAMPLE + 1) + CENTERJSAMPLE) * sizeof(JSAMPLE));
    JSAMPLE *table = range_limit_original;
    table += (MAXJSAMPLE + 1);
    
    range_limit_table = table;
    memset(table - (MAXJSAMPLE + 1), 0, (MAXJSAMPLE + 1) * sizeof(JSAMPLE));
    
    for (i = 0; i <= MAXJSAMPLE; i++) {
        table[i] = (JSAMPLE)i;
    }
    table += CENTERJSAMPLE;
    
    for (i = CENTERJSAMPLE; i < 2 * (MAXJSAMPLE + 1); i++) {
        table[i] = MAXJSAMPLE;
    }
    
    memset(table + (2 * (MAXJSAMPLE + 1)), 0,
           (2 * (MAXJSAMPLE + 1) - CENTERJSAMPLE) * sizeof(JSAMPLE));
    memcpy(table + (4 * (MAXJSAMPLE + 1) - CENTERJSAMPLE),
           range_limit_table, CENTERJSAMPLE * sizeof(JSAMPLE));
    
    return range_limit_table;
}

/*
 * Reduced-size IDCT: produce 2x2 output from 8x8 DCT block
 * 
 * Parameters:
 *   quantptr - Pointer to quantization table (8x8 array of multipliers)
 *   coef_block - Pointer to 8x8 block of input DCT coefficients  
 *   output_buf - Array of pointers to 2 output sample rows
 *   output_col - Starting column index in output rows
 *   sample_range_limit - Pointer to range limit table for clamping outputs
 * 
 * The function performs:
 * 1. Pass 1: Process columns, dequantize coefficients, store in workspace
 * 2. Pass 2: Process 2 rows from workspace, output 2x2 pixels
 */
extern "C" void idct_2x2(short *quantptr, JCOEFPTR coef_block, 
                         JSAMPARRAY output_buf, JDIMENSION output_col, 
                         JSAMPROW sample_range_limit)
{
    JLONG tmp0, tmp10, z1;
    JCOEFPTR inptr;
    ISLOW_MULT_TYPE *quantptr_slow;
    int *wsptr;
    JSAMPROW outptr;
    int ctr;
    int workspace[DCTSIZE * 2];   /* buffers data between passes */
    
    JSAMPLE *range_limit;
    if (sample_range_limit != nullptr) {
        range_limit = sample_range_limit;
    } else {
        range_limit = create_range_limit_table();
    }
    
    /* Pass 1: process columns from input, store into work array */
    inptr = coef_block;
    quantptr_slow = (ISLOW_MULT_TYPE *)quantptr;
    wsptr = workspace;
    
    for (ctr = DCTSIZE; ctr > 0; inptr++, quantptr_slow++, wsptr++, ctr--) {
        /* Don't bother to process columns 2,4,6 */
        if (ctr == DCTSIZE - 2 || ctr == DCTSIZE - 4 || ctr == DCTSIZE - 6) {
            continue;
        }
        
        if (inptr[DCTSIZE * 1] == 0 && inptr[DCTSIZE * 3] == 0 &&
            inptr[DCTSIZE * 5] == 0 && inptr[DCTSIZE * 7] == 0) {
            /* AC terms all zero; we need not examine terms 2,4,6 for 2x2 output */
            int dcval = LEFT_SHIFT(DEQUANTIZE(inptr[DCTSIZE * 0],
                                              quantptr_slow[DCTSIZE * 0]), PASS1_BITS);
            
            wsptr[DCTSIZE * 0] = dcval;
            wsptr[DCTSIZE * 1] = dcval;
            
            continue;
        }
        
        /* Even part */
        z1 = DEQUANTIZE(inptr[DCTSIZE * 0], quantptr_slow[DCTSIZE * 0]);
        tmp10 = LEFT_SHIFT(z1, CONST_BITS + 2);
        
        /* Odd part */
        z1 = DEQUANTIZE(inptr[DCTSIZE * 7], quantptr_slow[DCTSIZE * 7]);
        tmp0 = MULTIPLY(z1, -FIX_0_720959822);  /* sqrt(2) * ( c7-c5+c3-c1) */
        z1 = DEQUANTIZE(inptr[DCTSIZE * 5], quantptr_slow[DCTSIZE * 5]);
        tmp0 += MULTIPLY(z1, FIX_0_850430095);  /* sqrt(2) * (-c1+c3+c5+c7) */
        z1 = DEQUANTIZE(inptr[DCTSIZE * 3], quantptr_slow[DCTSIZE * 3]);
        tmp0 += MULTIPLY(z1, -FIX_1_272758580); /* sqrt(2) * (-c1+c3-c5-c7) */
        z1 = DEQUANTIZE(inptr[DCTSIZE * 1], quantptr_slow[DCTSIZE * 1]);
        tmp0 += MULTIPLY(z1, FIX_3_624509785);  /* sqrt(2) * ( c1+c3+c5+c7) */
        
        /* Final output stage */
        wsptr[DCTSIZE * 0] = (int)DESCALE(tmp10 + tmp0, CONST_BITS - PASS1_BITS + 2);
        wsptr[DCTSIZE * 1] = (int)DESCALE(tmp10 - tmp0, CONST_BITS - PASS1_BITS + 2);
    }
    
    /* Pass 2: process 2 rows from work array, store into output array */
    wsptr = workspace;
    for (ctr = 0; ctr < 2; ctr++) {
        outptr = output_buf[ctr] + output_col;
        
        /* Check for zero row */
        if (wsptr[1] == 0 && wsptr[3] == 0 && wsptr[5] == 0 && wsptr[7] == 0) {
            /* AC terms all zero */
            JSAMPLE dcval = range_limit[(int)DESCALE((JLONG)wsptr[0],
                                                      PASS1_BITS + 3) & RANGE_MASK];
            
            outptr[0] = dcval;
            outptr[1] = dcval;
            
            wsptr += DCTSIZE;  /* advance pointer to next row */
            continue;
        }
        
        /* Even part */
        tmp10 = LEFT_SHIFT((JLONG)wsptr[0], CONST_BITS + 2);
        
        /* Odd part */
        tmp0 = MULTIPLY((JLONG)wsptr[7], -FIX_0_720959822) + /* sqrt(2) * ( c7-c5+c3-c1) */
               MULTIPLY((JLONG)wsptr[5],  FIX_0_850430095) + /* sqrt(2) * (-c1+c3+c5+c7) */
               MULTIPLY((JLONG)wsptr[3], -FIX_1_272758580) + /* sqrt(2) * (-c1+c3-c5-c7) */
               MULTIPLY((JLONG)wsptr[1],  FIX_3_624509785);  /* sqrt(2) * ( c1+c3+c5+c7) */
        
        /* Final output stage */
        outptr[0] = range_limit[(int)DESCALE(tmp10 + tmp0,
                                             CONST_BITS + PASS1_BITS + 3 + 2) &
                                RANGE_MASK];
        outptr[1] = range_limit[(int)DESCALE(tmp10 - tmp0,
                                             CONST_BITS + PASS1_BITS + 3 + 2) &
                                RANGE_MASK];
        
        wsptr += DCTSIZE;  /* advance pointer to next row */
    }
}
