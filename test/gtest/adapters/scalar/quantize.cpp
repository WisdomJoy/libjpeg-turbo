/*
 * Scalar adapter for quantize
 * Extracted from libjpeg-turbo src/jcdctmgr.c
 */

#include <stdint.h>

#ifndef BITS_IN_JSAMPLE
#define BITS_IN_JSAMPLE 8   /* use 8 for 8-bit samples, 12 for 12-bit samples */
#endif

typedef short DCTELEM;
typedef short JCOEF;
typedef JCOEF *JCOEFPTR;

#define DCTSIZE2 64

#if BITS_IN_JSAMPLE == 8
typedef unsigned short UDCTELEM;
typedef unsigned int UDCTELEM2;
#else
typedef unsigned int UDCTELEM;
typedef unsigned long UDCTELEM2;
#endif

extern "C" void quantize(JCOEFPTR coef_block, DCTELEM *divisors, DCTELEM *workspace)
{
    int i;
    DCTELEM temp;
    JCOEFPTR output_ptr = coef_block;

#if BITS_IN_JSAMPLE == 8
    UDCTELEM recip, corr;
    int shift;
    UDCTELEM2 product;

    for (i = 0; i < DCTSIZE2; i++) {
        temp = workspace[i];
        recip = divisors[i + DCTSIZE2 * 0];
        corr =  divisors[i + DCTSIZE2 * 1];
        shift = divisors[i + DCTSIZE2 * 3];

        if (temp < 0) {
            temp = -temp;
            product = (UDCTELEM2)(temp + corr) * recip;
            product >>= shift + sizeof(DCTELEM) * 8;
            temp = (DCTELEM)product;
            temp = -temp;
        } else {
            product = (UDCTELEM2)(temp + corr) * recip;
            product >>= shift + sizeof(DCTELEM) * 8;
            temp = (DCTELEM)product;
        }
        output_ptr[i] = (JCOEF)temp;
    }
#else
    register DCTELEM qval;

    for (i = 0; i < DCTSIZE2; i++) {
        qval = divisors[i];
        temp = workspace[i];
        if (temp < 0) {
            temp = -temp;
            temp += qval >> 1;
            if (temp >= qval) temp /= qval; else temp = 0;
            temp = -temp;
        } else {
            temp += qval >> 1;
            if (temp >= qval) temp /= qval; else temp = 0;
        }
        output_ptr[i] = (JCOEF)temp;
    }
#endif
}
