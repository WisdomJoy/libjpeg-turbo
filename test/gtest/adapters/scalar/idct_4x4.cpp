/*
 * Scalar adapter for idct_4x4
 * Extracted from libjpeg-turbo src/jidctred.c
 * 
 * Reduced-size inverse DCT that produces 4x4 output from 8x8 DCT block.
 * This enables efficient image scaling during JPEG decompression.
 */

#include <stdint.h>
#include <stddef.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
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
 * Pre-calculated fixed-point constants for 4x4 IDCT
 */
#define FIX_0_211164243  ((JLONG)1730)    /* FIX(0.211164243) */
#define FIX_0_509795579  ((JLONG)4176)    /* FIX(0.509795579) */
#define FIX_0_601344887  ((JLONG)4926)    /* FIX(0.601344887) */
#define FIX_0_765366865  ((JLONG)6270)    /* FIX(0.765366865) */
#define FIX_0_899976223  ((JLONG)7373)    /* FIX(0.899976223) */
#define FIX_1_061594337  ((JLONG)8697)    /* FIX(1.061594337) */
#define FIX_1_451774981  ((JLONG)11893)   /* FIX(1.451774981) */
#define FIX_1_847759065  ((JLONG)15137)   /* FIX(1.847759065) */
#define FIX_2_172734803  ((JLONG)17799)   /* FIX(2.172734803) */
#define FIX_2_562915447  ((JLONG)20995)   /* FIX(2.562915447) */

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
 * Reduced-size IDCT: produce 4x4 output from 8x8 DCT block
 * 
 * Parameters:
 *   quantptr - Pointer to quantization table (8x8 array of multipliers)
 *   coef_block - Pointer to 8x8 block of input DCT coefficients  
 *   output_buf - Array of pointers to 4 output sample rows
 *   output_col - Starting column index in output rows
 *   sample_range_limit - Pointer to range limit table for clamping outputs
 * 
 * The function performs:
 * 1. Pass 1: Process columns, dequantize coefficients, store in workspace
 * 2. Pass 2: Process 4 rows from workspace, output 4x4 pixels
 */
extern "C" void idct_4x4(short *quantptr, JCOEFPTR coef_block, 
                         JSAMPARRAY output_buf, JDIMENSION output_col, 
                         JSAMPROW sample_range_limit)
{
    JLONG tmp0, tmp2, tmp10, tmp12;
    JLONG z1, z2, z3, z4;
    JCOEFPTR inptr;
    ISLOW_MULT_TYPE *quantptr_slow;
    int *wsptr;
    JSAMPROW outptr;
    int ctr;
    int workspace[DCTSIZE * 4];   /* buffers data between passes */
    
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
        /* Don't bother to process column 4, because second pass won't use it */
        if (ctr == DCTSIZE - 4) {
            continue;
        }
        
        if (inptr[DCTSIZE * 1] == 0 && inptr[DCTSIZE * 2] == 0 &&
            inptr[DCTSIZE * 3] == 0 && inptr[DCTSIZE * 5] == 0 &&
            inptr[DCTSIZE * 6] == 0 && inptr[DCTSIZE * 7] == 0) {
            /* AC terms all zero; we need not examine term 4 for 4x4 output */
            int dcval = LEFT_SHIFT(DEQUANTIZE(inptr[DCTSIZE * 0],
                                              quantptr_slow[DCTSIZE * 0]), PASS1_BITS);
            
            wsptr[DCTSIZE * 0] = dcval;
            wsptr[DCTSIZE * 1] = dcval;
            wsptr[DCTSIZE * 2] = dcval;
            wsptr[DCTSIZE * 3] = dcval;
            
            continue;
        }
        
        /* Even part */
        tmp0 = DEQUANTIZE(inptr[DCTSIZE * 0], quantptr_slow[DCTSIZE * 0]);
        tmp0 = LEFT_SHIFT(tmp0, CONST_BITS + 1);
        
        z2 = DEQUANTIZE(inptr[DCTSIZE * 2], quantptr_slow[DCTSIZE * 2]);
        z3 = DEQUANTIZE(inptr[DCTSIZE * 6], quantptr_slow[DCTSIZE * 6]);
        
        tmp2 = MULTIPLY(z2, FIX_1_847759065) + MULTIPLY(z3, -FIX_0_765366865);
        
        tmp10 = tmp0 + tmp2;
        tmp12 = tmp0 - tmp2;
        
        /* Odd part */
        z1 = DEQUANTIZE(inptr[DCTSIZE * 7], quantptr_slow[DCTSIZE * 7]);
        z2 = DEQUANTIZE(inptr[DCTSIZE * 5], quantptr_slow[DCTSIZE * 5]);
        z3 = DEQUANTIZE(inptr[DCTSIZE * 3], quantptr_slow[DCTSIZE * 3]);
        z4 = DEQUANTIZE(inptr[DCTSIZE * 1], quantptr_slow[DCTSIZE * 1]);
        
        tmp0 = MULTIPLY(z1, -FIX_0_211164243) + /* sqrt(2) * ( c3-c1) */
               MULTIPLY(z2,  FIX_1_451774981) + /* sqrt(2) * ( c3+c7) */
               MULTIPLY(z3, -FIX_2_172734803) + /* sqrt(2) * (-c1-c5) */
               MULTIPLY(z4,  FIX_1_061594337);  /* sqrt(2) * ( c5+c7) */
        
        tmp2 = MULTIPLY(z1, -FIX_0_509795579) + /* sqrt(2) * (c7-c5) */
               MULTIPLY(z2, -FIX_0_601344887) + /* sqrt(2) * (c5-c1) */
               MULTIPLY(z3,  FIX_0_899976223) + /* sqrt(2) * (c3-c7) */
               MULTIPLY(z4,  FIX_2_562915447);  /* sqrt(2) * (c1+c3) */
        
        /* Final output stage */
        wsptr[DCTSIZE * 0] = (int)DESCALE(tmp10 + tmp2, CONST_BITS - PASS1_BITS + 1);
        wsptr[DCTSIZE * 3] = (int)DESCALE(tmp10 - tmp2, CONST_BITS - PASS1_BITS + 1);
        wsptr[DCTSIZE * 1] = (int)DESCALE(tmp12 + tmp0, CONST_BITS - PASS1_BITS + 1);
        wsptr[DCTSIZE * 2] = (int)DESCALE(tmp12 - tmp0, CONST_BITS - PASS1_BITS + 1);
    }
    
    /* Pass 2: process 4 rows from work array, store into output array */
    wsptr = workspace;
    for (ctr = 0; ctr < 4; ctr++) {
        outptr = output_buf[ctr] + output_col;
        
        /* Check for zero row */
        if (wsptr[1] == 0 && wsptr[2] == 0 && wsptr[3] == 0 &&
            wsptr[5] == 0 && wsptr[6] == 0 && wsptr[7] == 0) {
            /* AC terms all zero */
            JSAMPLE dcval = range_limit[(int)DESCALE((JLONG)wsptr[0],
                                                      PASS1_BITS + 3) & RANGE_MASK];
            
            outptr[0] = dcval;
            outptr[1] = dcval;
            outptr[2] = dcval;
            outptr[3] = dcval;
            
            wsptr += DCTSIZE;  /* advance pointer to next row */
            continue;
        }
        
        /* Even part */
        tmp0 = LEFT_SHIFT((JLONG)wsptr[0], CONST_BITS + 1);
        
        tmp2 = MULTIPLY((JLONG)wsptr[2],  FIX_1_847759065) +
               MULTIPLY((JLONG)wsptr[6], -FIX_0_765366865);
        
        tmp10 = tmp0 + tmp2;
        tmp12 = tmp0 - tmp2;
        
        /* Odd part */
        z1 = (JLONG)wsptr[7];
        z2 = (JLONG)wsptr[5];
        z3 = (JLONG)wsptr[3];
        z4 = (JLONG)wsptr[1];
        
        tmp0 = MULTIPLY(z1, -FIX_0_211164243) + /* sqrt(2) * ( c3-c1) */
               MULTIPLY(z2,  FIX_1_451774981) + /* sqrt(2) * ( c3+c7) */
               MULTIPLY(z3, -FIX_2_172734803) + /* sqrt(2) * (-c1-c5) */
               MULTIPLY(z4,  FIX_1_061594337);  /* sqrt(2) * ( c5+c7) */
        
        tmp2 = MULTIPLY(z1, -FIX_0_509795579) + /* sqrt(2) * (c7-c5) */
               MULTIPLY(z2, -FIX_0_601344887) + /* sqrt(2) * (c5-c1) */
               MULTIPLY(z3,  FIX_0_899976223) + /* sqrt(2) * (c3-c7) */
               MULTIPLY(z4,  FIX_2_562915447);  /* sqrt(2) * (c1+c3) */
        
        /* Final output stage */
        outptr[0] = range_limit[(int)DESCALE(tmp10 + tmp2,
                                             CONST_BITS + PASS1_BITS + 3 + 1) &
                                RANGE_MASK];
        outptr[3] = range_limit[(int)DESCALE(tmp10 - tmp2,
                                             CONST_BITS + PASS1_BITS + 3 + 1) &
                                RANGE_MASK];
        outptr[1] = range_limit[(int)DESCALE(tmp12 + tmp0,
                                             CONST_BITS + PASS1_BITS + 3 + 1) &
                                RANGE_MASK];
        outptr[2] = range_limit[(int)DESCALE(tmp12 - tmp0,
                                             CONST_BITS + PASS1_BITS + 3 + 1) &
                                RANGE_MASK];
        
        wsptr += DCTSIZE;  /* advance pointer to next row */
    }
}
