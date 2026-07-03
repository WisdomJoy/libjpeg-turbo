/*
 * Scalar adapter for encode_mcu_AC_first_prepare
 * Extracted from libjpeg-turbo src/jcphuff.c
 * 
 * Progressive Huffman encoding: data preparation for AC first scan.
 * This function prepares DCT coefficients for the first AC scan of
 * progressive JPEG encoding (spectral selection or first pass of
 * successive approximation).
 */

#include <stdint.h>
#include <stddef.h>
#include <limits.h>

typedef short JCOEF;
typedef unsigned short UJCOEF;

#define DCTSIZE 8
#define DCTSIZE2 64

/*
 * Progressive Huffman encoding: prepare data for AC first scan
 * 
 * Parameters:
 *   block - 8x8 block of DCT coefficients (64 elements)
 *   jpeg_natural_order_start - pointer to start of zigzag scan order array
 *   Sl - spectral length (number of coefficients to process)
 *   Al - point transform parameter (shift amount)
 *   values - output array for transformed values (size: DCTSIZE2 * 2)
 *            values[0..DCTSIZE2-1] = absolute values after point transform
 *            values[DCTSIZE2..2*DCTSIZE2-1] = diff values (for encoding)
 *   bits - output array for zerobits bitmap (size depends on size_t size)
 * 
 * This function processes Sl coefficients starting from jpeg_natural_order_start,
 * computes absolute values after point transform, computes diff values for
 * negative coefficients, and generates a zerobits bitmap indicating which
 * coefficients are non-zero after point transform.
 */
extern "C" void encode_mcu_AC_first_prepare(const JCOEF *block,
                                           const int *jpeg_natural_order_start,
                                           int Sl, int Al,
                                           UJCOEF *values, size_t *bits)
{
    if (!block || !jpeg_natural_order_start || !values || !bits) {
        return;
    }
    
    if (Sl <= 0 || Sl > DCTSIZE2) {
        return;
    }
    
    register int k, temp, temp2;
    size_t zerobits = 0U;
    int Sl0 = Sl;
    
    /* For 32-bit size_t, process in two parts if Sl > 32 */
    /* Check size_t size - assume 8 bytes on 64-bit systems, 4 bytes on 32-bit */
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || (defined(__SIZEOF_SIZE_T__) && __SIZEOF_SIZE_T__ == 8)
    /* 64-bit size_t - no special handling needed */
#else
    /* 32-bit size_t - limit to 32 coefficients per pass */
    if (Sl0 > 32) {
        Sl0 = 32;
    }
#endif
    
    /* Process first Sl0 coefficients */
    for (k = 0; k < Sl0; k++) {
        temp = block[jpeg_natural_order_start[k]];
        if (temp == 0) {
            continue;
        }
        
        /* Compute absolute value */
        temp2 = temp >> (CHAR_BIT * sizeof(int) - 1);
        temp ^= temp2;
        temp -= temp2;              /* temp is abs value of input */
        
        /* Apply point transform */
        temp >>= Al;
        
        /* Watch out for case that nonzero coef is zero after point transform */
        if (temp == 0) {
            continue;
        }
        
        /* For a negative coef, want temp2 = bitwise complement of abs(coef) */
        temp2 ^= temp;
        
        values[k] = (UJCOEF)temp;
        values[k + DCTSIZE2] = (UJCOEF)temp2;
        zerobits |= ((size_t)1U) << k;
    }
    
    bits[0] = zerobits;
    
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || (defined(__SIZEOF_SIZE_T__) && __SIZEOF_SIZE_T__ == 8)
    /* 64-bit size_t - single pass handles all coefficients */
#else
    /* For 32-bit size_t, process remaining coefficients */
    zerobits = 0U;
    
    if (Sl > 32) {
        Sl -= 32;
        jpeg_natural_order_start += 32;
        values += 32;
        
        for (k = 0; k < Sl; k++) {
            temp = block[jpeg_natural_order_start[k]];
            if (temp == 0) {
                continue;
            }
            
            temp2 = temp >> (CHAR_BIT * sizeof(int) - 1);
            temp ^= temp2;
            temp -= temp2;
            temp >>= Al;
            
            if (temp == 0) {
                continue;
            }
            
            temp2 ^= temp;
            
            values[k] = (UJCOEF)temp;
            values[k + DCTSIZE2] = (UJCOEF)temp2;
            zerobits |= ((size_t)1U) << k;
        }
    }
    
    bits[1] = zerobits;
#endif
}
