/*
 * Scalar adapter for encode_mcu_AC_refine_prepare
 * Extracted from libjpeg-turbo src/jcphuff.c
 * 
 * Progressive Huffman encoding: data preparation for AC refine scan.
 * This function prepares DCT coefficients for AC refinement scan of
 * progressive JPEG encoding (successive approximation refinement).
 * 
 * Parameters:
 *   block - Pointer to 8x8 DCT coefficient block
 *   jpeg_natural_order_start - Pointer to start position in zig-zag scan order array
 *                              (typically jpeg_natural_order + Ss where Ss is the
 *                              start of spectral selection range)
 *   Sl - Number of coefficients to process (end - start + 1)
 *   Al - Point transform shift amount (Al parameter from JPEG spec)
 *   absvalues - Output array for absolute values (size: DCTSIZE2)
 *   bits - Output array for zerobits and signbits bitmaps
 *          For 64-bit size_t: bits[0]=zerobits, bits[1]=signbits
 *          For 32-bit size_t: bits[0]=zerobits1, bits[1]=zerobits2,
 *                             bits[2]=signbits1, bits[3]=signbits2
 * 
 * Returns:
 *   EOB (End Of Block) position - index of last newly-nonzero coefficient
 */

#include <stdint.h>
#include <stddef.h>
#include <limits.h>

typedef short JCOEF;
typedef unsigned short UJCOEF;

#define DCTSIZE 8
#define DCTSIZE2 64

/*
 * JPEG natural order (zigzag scan order)
 * This is the standard zig-zag scan order for DCT coefficients.
 * The jpeg_natural_order_start parameter in the function should point
 * to a position within this array, typically jpeg_natural_order + Ss
 * where Ss is the start of the spectral selection range.
 */
static const int jpeg_natural_order[DCTSIZE2] = {
    0,  1,  8, 16,  9,  2,  3, 10,
   17, 24, 32, 25, 18, 11,  4,  5,
   12, 19, 26, 33, 40, 48, 41, 34,
   27, 20, 13,  6,  7, 14, 21, 28,
   35, 42, 49, 56, 57, 50, 43, 36,
   29, 22, 15, 23, 30, 37, 44, 51,
   58, 59, 52, 45, 38, 31, 39, 46,
   53, 60, 61, 54, 47, 55, 62, 63
};

extern "C" int encode_mcu_AC_refine_prepare(const JCOEF *block,
                                           const int *jpeg_natural_order_start,
                                           int Sl, int Al,
                                           UJCOEF *absvalues, size_t *bits)
{
    if (!block || !jpeg_natural_order_start || !absvalues || !bits) {
        return 0;
    }
    
    if (Sl <= 0 || Sl > DCTSIZE2) {
        return 0;
    }
    
    register int k, temp, temp2;
    int EOB = 0;
    size_t zerobits = 0U, signbits = 0U;
    int Sl0 = Sl;
    
    /* For 32-bit size_t, process in two parts if Sl > 32 */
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
        
        /* Compute absolute value */
        temp2 = temp >> (CHAR_BIT * sizeof(int) - 1);
        temp ^= temp2;
        temp -= temp2;              /* temp is abs value of input */
        
        /* Apply point transform */
        temp >>= Al;
        
        absvalues[k] = (UJCOEF)temp;  /* save abs value for main pass */
        
        if (temp != 0) {
            zerobits |= ((size_t)1U) << k;
            signbits |= ((size_t)(temp2 + 1)) << k;
        }
        
        if (temp == 1) {
            EOB = k;  /* EOB = index of last newly-nonzero coef */
        }
    }
    
    bits[0] = zerobits;
    
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || (defined(__SIZEOF_SIZE_T__) && __SIZEOF_SIZE_T__ == 8)
    /* 64-bit size_t - single pass handles all coefficients */
    bits[1] = signbits;
#else
    /* For 32-bit size_t, process remaining coefficients */
    bits[2] = signbits;
    zerobits = 0U;
    signbits = 0U;
    
    if (Sl > 32) {
        Sl -= 32;
        jpeg_natural_order_start += 32;
        absvalues += 32;
        
        for (k = 0; k < Sl; k++) {
            temp = block[jpeg_natural_order_start[k]];
            
            temp2 = temp >> (CHAR_BIT * sizeof(int) - 1);
            temp ^= temp2;
            temp -= temp2;
            temp >>= Al;
            
            absvalues[k] = (UJCOEF)temp;
            
            if (temp != 0) {
                zerobits |= ((size_t)1U) << k;
                signbits |= ((size_t)(temp2 + 1)) << k;
            }
            
            if (temp == 1) {
                EOB = k + 32;  /* EOB position with offset */
            }
        }
    }
    
    bits[1] = zerobits;
    bits[3] = signbits;
#endif
    
    return EOB;
}
