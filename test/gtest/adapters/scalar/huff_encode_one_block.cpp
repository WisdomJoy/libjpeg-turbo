/*
 * Scalar adapter for huff_encode_one_block
 * Extracted from libjpeg-turbo src/jchuff.c
 * 
 * Huffman entropy encoding implementation that encodes one block of DCT coefficients
 * into a compressed bitstream using DC and AC Huffman tables.
 */

#include <stdint.h>
#include <stddef.h>
#include <limits.h>
#include <string.h>

/* Type definitions */
typedef short JCOEF;
typedef JCOEF *JCOEFPTR;
typedef unsigned char JOCTET;

/* DCT size */
#define DCTSIZE 8
#define DCTSIZE2 64

/* Bit buffer size - use 64-bit for scalar version */
#define BIT_BUF_SIZE 64
#if defined(__x86_64__) && defined(__ILP32__)
typedef unsigned long long bit_buf_type;
#elif (defined(SIZEOF_SIZE_T) && SIZEOF_SIZE_T == 8) || defined(_WIN64)
typedef size_t bit_buf_type;
#else
typedef size_t bit_buf_type;
#endif

/* Huffman table structure */
typedef struct {
    unsigned int ehufco[256];     /* code for each symbol */
    char ehufsi[256];             /* length of code for each symbol */
} c_derived_tbl;

/* JPEG natural order (zigzag scan order) */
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

/* Bit counting - simplified version */
#ifndef USE_CLZ_INTRINSIC
#define USE_CLZ_INTRINSIC
#endif

#ifdef USE_CLZ_INTRINSIC
#if defined(_MSC_VER) && !defined(__clang__)
#define JPEG_NBITS_NONZERO(x)  (32 - _CountLeadingZeros(x))
#else
#define JPEG_NBITS_NONZERO(x)  (32 - __builtin_clz(x))
#endif
#define JPEG_NBITS(x)          (x ? JPEG_NBITS_NONZERO(x) : 0)
#else
/* Fallback for systems without CLZ */
static inline int JPEG_NBITS_NONZERO(unsigned int x) {
    int nbits = 0;
    if (x >= 0x10000) { x >>= 16; nbits += 16; }
    if (x >= 0x100)   { x >>= 8;  nbits += 8; }
    if (x >= 0x10)    { x >>= 4;  nbits += 4; }
    if (x >= 0x4)     { x >>= 2;  nbits += 2; }
    if (x >= 0x2)     { x >>= 1;  nbits += 1; }
    return nbits + 1;
}
#define JPEG_NBITS(x)          (x ? JPEG_NBITS_NONZERO(x) : 0)
#endif

/* Bit buffer operations */
#define BUFSIZE (DCTSIZE2 * 8)

/* Simplified state structure for adapter */
typedef struct {
    JOCTET *buffer;
    size_t buffer_size;
    size_t buffer_pos;
    bit_buf_type put_buffer;
    int free_bits;
} simple_state;

/* Emit byte with buffer management */
static inline void emit_byte(simple_state *state, JOCTET val) {
    if (state->buffer_pos < state->buffer_size) {
        state->buffer[state->buffer_pos++] = val;
    }
}

/* Flush bit buffer */
static void flush_bits(simple_state *state) {
    int put_bits = BIT_BUF_SIZE - state->free_bits;
    bit_buf_type put_buffer = state->put_buffer;
    
    while (put_bits >= 8) {
        put_bits -= 8;
        JOCTET temp = (JOCTET)(put_buffer >> put_bits);
        emit_byte(state, temp);
        /* Handle 0xFF stuffing */
        if (temp == 0xFF) {
            emit_byte(state, 0x00);
        }
    }
    
    if (put_bits > 0) {
        JOCTET temp = (JOCTET)((put_buffer << (8 - put_bits)) | (0xFF >> put_bits));
        emit_byte(state, temp);
        if (temp == 0xFF) {
            emit_byte(state, 0x00);
        }
    }
    
    state->put_buffer = 0;
    state->free_bits = BIT_BUF_SIZE;
}

/* Put bits into buffer */
#define PUT_AND_FLUSH(code, size) { \
    state->put_buffer = (state->put_buffer << (size + state->free_bits)) | (code >> -state->free_bits); \
    flush_bits(state); \
    state->free_bits += BIT_BUF_SIZE; \
    state->put_buffer = code; \
}

#define PUT_BITS(code, size) { \
    state->free_bits -= size; \
    if (state->free_bits < 0) { \
        PUT_AND_FLUSH(code, size) \
    } else { \
        state->put_buffer = (state->put_buffer << size) | code; \
    } \
}

/* Put code with temp value */
#define PUT_CODE(code, size) { \
    temp &= (((bit_buf_type)1) << nbits) - 1; \
    temp |= code << nbits; \
    nbits += size; \
    PUT_BITS(temp, nbits) \
}

/*
 * Simplified Huffman encoding function
 * Encodes one block of DCT coefficients using DC and AC Huffman tables
 * 
 * Parameters:
 *   block - 8x8 block of DCT coefficients (64 elements)
 *   last_dc_val - previous DC coefficient value for difference encoding
 *   dctbl - DC Huffman table
 *   actbl - AC Huffman table  
 *   output_buffer - buffer to store encoded data
 *   output_size - size of output buffer
 * 
 * Returns:
 *   Number of bytes written to output_buffer, or 0 on error
 */
extern "C" size_t huff_encode_one_block(JCOEFPTR block, int last_dc_val,
                                       c_derived_tbl *dctbl, c_derived_tbl *actbl,
                                       JOCTET *output_buffer, size_t output_size) {
    if (!block || !dctbl || !actbl || !output_buffer || output_size == 0) {
        return 0;
    }
    
    simple_state state_obj;
    simple_state *state = &state_obj;  // Use pointer for macros
    state->buffer = output_buffer;
    state->buffer_size = output_size;
    state->buffer_pos = 0;
    state->put_buffer = 0;
    state->free_bits = BIT_BUF_SIZE;
    
    int temp, nbits;
    /* max_coef_bits: Maximum number of bits needed to represent a coefficient.
     * For 8-bit JPEG data: data_precision = 8, so max_coef_bits = 8 + 2 = 10.
     * For 12-bit JPEG data: data_precision = 12, so max_coef_bits = 12 + 2 = 14.
     * We use 16 here for safety, which covers both 8-bit and 12-bit cases.
     * In the actual libjpeg-turbo code, this is: state->cinfo->data_precision + 2
     */
    int max_coef_bits = 16;
    
    /* Encode the DC coefficient difference per section F.1.2.1 */
    temp = block[0] - last_dc_val;
    
    /* Save original difference value for encoding (needed by PUT_CODE) */
    int dc_diff = temp;
    
    /* Branch-less absolute value */
    nbits = temp >> (CHAR_BIT * sizeof(int) - 1);
    temp += nbits;
    nbits ^= temp;
    
    /* Find the number of bits needed for the magnitude */
    nbits = JPEG_NBITS(nbits);
    
    /* Check for out-of-range coefficient values.
     * Since we're encoding a difference, the range limit is twice as much.
     */
    if (nbits > max_coef_bits + 1) {
        return 0;  /* Error */
    }
    
    /* Emit the Huffman-coded symbol for the number of bits.
     * PUT_CODE uses temp variable, so we restore the original difference value.
     */
    if (nbits < 256 && dctbl->ehufsi[nbits] > 0) {
        temp = dc_diff;  /* Restore original difference for PUT_CODE */
        PUT_CODE(dctbl->ehufco[nbits], dctbl->ehufsi[nbits])
    } else {
        return 0;  /* Error */
    }
    
    /* Encode the AC coefficients per section F.1.2.2 */
    {
        int r = 0;  /* r = run length of zeros */
        
#define kloop(jpeg_natural_order_of_k) { \
    if ((temp = block[jpeg_natural_order_of_k]) == 0) { \
        r += 16; \
    } else { \
        /* Branch-less absolute value */ \
        nbits = temp >> (CHAR_BIT * sizeof(int) - 1); \
        temp += nbits; \
        nbits ^= temp; \
        nbits = JPEG_NBITS_NONZERO(nbits); \
        /* Check for out-of-range coefficient values */ \
        if (nbits > max_coef_bits) { \
            return 0;  /* Error */ \
        } \
        /* if run length > 15, must emit special run-length-16 codes (0xF0) */ \
        while (r >= 16 * 16) { \
            r -= 16 * 16; \
            if (actbl->ehufsi[0xf0] > 0) { \
                PUT_BITS(actbl->ehufco[0xf0], actbl->ehufsi[0xf0]) \
            } else { \
                return 0;  /* Error */ \
            } \
        } \
        /* Emit Huffman symbol for run length / number of bits */ \
        r += nbits; \
        if (r < 256 && actbl->ehufsi[r] > 0) { \
            temp = block[jpeg_natural_order_of_k]; \
            PUT_CODE(actbl->ehufco[r], actbl->ehufsi[r]) \
        } else { \
            return 0;  /* Error */ \
        } \
        r = 0; \
    } \
}
        
        /* One iteration for each value in jpeg_natural_order[] */
        kloop(1);   kloop(8);   kloop(16);  kloop(9);   kloop(2);   kloop(3);
        kloop(10);  kloop(17);  kloop(24);  kloop(32);  kloop(25);  kloop(18);
        kloop(11);  kloop(4);   kloop(5);   kloop(12);  kloop(19);  kloop(26);
        kloop(33);  kloop(40);  kloop(48);  kloop(41);  kloop(34);  kloop(27);
        kloop(20);  kloop(13);  kloop(6);   kloop(7);   kloop(14);  kloop(21);
        kloop(28);  kloop(35);  kloop(42);  kloop(49);  kloop(56);  kloop(57);
        kloop(50);  kloop(43);  kloop(36);  kloop(29);  kloop(22);  kloop(15);
        kloop(23);  kloop(30);  kloop(37);  kloop(44);  kloop(51);  kloop(58);
        kloop(59);  kloop(52);  kloop(45);  kloop(38);  kloop(31);  kloop(39);
        kloop(46);  kloop(53);  kloop(60);  kloop(61);  kloop(54);  kloop(47);
        kloop(55);  kloop(62);  kloop(63);
        
        /* If the last coef(s) were zero, emit an end-of-block code */
        if (r > 0) {
            if (actbl->ehufsi[0] > 0) {
                PUT_BITS(actbl->ehufco[0], actbl->ehufsi[0])
            } else {
                return 0;  /* Error */
            }
        }
    }
    
    /* Flush remaining bits */
    flush_bits(state);
    
    return state->buffer_pos;
}
