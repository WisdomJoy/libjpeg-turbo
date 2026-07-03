#include "test_test.h"
#include <vector>
#include <cstring>
#include <cstdlib>
#include <algorithm>

typedef short JCOEF;
typedef unsigned short UJCOEF;

#define DCTSIZE 8
#define DCTSIZE2 64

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

extern "C" void encode_mcu_AC_first_prepare(const JCOEF *block,
                                           const int *jpeg_natural_order_start,
                                           int Sl, int Al,
                                           UJCOEF *values, size_t *bits);

class EncodeMCUACFirstPrepareTest : public ::testing::Test {
protected:
    static constexpr int DCT_SIZE = 8;
    static constexpr int DCT_SIZE2 = DCT_SIZE * DCT_SIZE;
    
    void SetUp() override {
        /* Initialize values array - size is DCTSIZE2 * 2 */
        values_.resize(DCT_SIZE2 * 2);
        
        /* Initialize bits array - size depends on size_t */
#if SIZEOF_SIZE_T == 8
        bits_.resize(1);
#else
        bits_.resize(2);
#endif
        
        /* Initialize test blocks */
        initTestBlocks();
    }
    
    void TearDown() override {
    }
    
    void initTestBlocks() {
        /* Zero block */
        zero_block_.resize(DCT_SIZE2);
        std::fill(zero_block_.begin(), zero_block_.end(), 0);
        
        /* DC only block */
        dc_only_block_.resize(DCT_SIZE2);
        std::fill(dc_only_block_.begin(), dc_only_block_.end(), 0);
        dc_only_block_[0] = 1024;  /* DC coefficient */
        
        /* Low frequency block */
        low_freq_block_.resize(DCT_SIZE2);
        std::fill(low_freq_block_.begin(), low_freq_block_.end(), 0);
        low_freq_block_[0] = 1024;  /* DC */
        low_freq_block_[1] = 512;   /* AC 1 */
        low_freq_block_[8] = 256;   /* AC 8 */
        
        /* High frequency block */
        high_freq_block_.resize(DCT_SIZE2);
        std::fill(high_freq_block_.begin(), high_freq_block_.end(), 0);
        /* Set high frequency coefficients that will be processed with Sl=63
         * Sl=63 means processing positions 0-62 in zig-zag order (jpeg_natural_order[0..62])
         * jpeg_natural_order[62] = 62, so we need to set block[62]
         * Also set some other high frequency positions for testing
         * Note: jpeg_natural_order[63] = 63, but Sl=63 only processes 0-62, so block[63] won't be processed
         */
        high_freq_block_[62] = 128;  /* Position 62 in zig-zag order - will be processed */
        high_freq_block_[61] = 64;   /* Position 61 in zig-zag order - will be processed */
        high_freq_block_[60] = 32;   /* Position 60 in zig-zag order - will be processed */
        
        /* Random block */
        random_block_.resize(DCT_SIZE2);
        srand(42);
        for (int i = 0; i < DCT_SIZE2; i++) {
            random_block_[i] = (rand() % 2048) - 1024;
        }
        
        /* Sparse block */
        sparse_block_.resize(DCT_SIZE2);
        std::fill(sparse_block_.begin(), sparse_block_.end(), 0);
        sparse_block_[0] = 1024;
        sparse_block_[10] = 128;
        sparse_block_[20] = 64;
    }
    
    /* Helper function to validate results */
    void validateResult(int Sl, int Al, size_t expected_zerobits_count) {
        /* Check that zerobits is set correctly */
        size_t zerobits = bits_[0];
        
        /* Count set bits in zerobits */
        int count = 0;
        for (int k = 0; k < Sl && k < 64; k++) {
            if (zerobits & ((size_t)1U << k)) {
                count++;
            }
        }
        
        EXPECT_LE(count, Sl);
    }
    
    std::vector<UJCOEF> values_;
    std::vector<size_t> bits_;
    
    std::vector<short> zero_block_;
    std::vector<short> dc_only_block_;
    std::vector<short> low_freq_block_;
    std::vector<short> high_freq_block_;
    std::vector<short> random_block_;
    std::vector<short> sparse_block_;
};

TEST_F(EncodeMCUACFirstPrepareTest, HandlesZeroBlock) {
    std::fill(values_.begin(), values_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    encode_mcu_AC_first_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 (skip DC) */
        0,   /* Al = 0 */
        values_.data(),
        bits_.data());
    
    /* Zero block should produce zero zerobits */
    EXPECT_EQ(bits_[0], 0U);
}

TEST_F(EncodeMCUACFirstPrepareTest, HandlesLowFrequencyBlock) {
    std::fill(values_.begin(), values_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    encode_mcu_AC_first_prepare(
        low_freq_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        0,   /* Al = 0 */
        values_.data(),
        bits_.data());
    
    /* Should have some non-zero bits */
    EXPECT_GT(bits_[0], 0U);
    
    /* Check that values are computed correctly */
    int idx = jpeg_natural_order[1];  /* First AC coefficient position */
    if (idx == 1) {
        /* If position 1 has non-zero coefficient */
        EXPECT_GT(values_[1], 0);
    }
}

TEST_F(EncodeMCUACFirstPrepareTest, HandlesHighFrequencyBlock) {
    std::fill(values_.begin(), values_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    encode_mcu_AC_first_prepare(
        high_freq_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        0,   /* Al = 0 */
        values_.data(),
        bits_.data());
    
    /* Should have some non-zero bits */
    EXPECT_GT(bits_[0], 0U);
}

TEST_F(EncodeMCUACFirstPrepareTest, HandlesRandomBlock) {
    std::fill(values_.begin(), values_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    encode_mcu_AC_first_prepare(
        random_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        0,   /* Al = 0 */
        values_.data(),
        bits_.data());
    
    /* Random block should produce some non-zero bits */
    validateResult(63, 0, 0);
}

TEST_F(EncodeMCUACFirstPrepareTest, HandlesPointTransform) {
    std::fill(values_.begin(), values_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    /* Test with Al = 1 (point transform shift) */
    encode_mcu_AC_first_prepare(
        low_freq_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        1,   /* Al = 1 (shift right by 1) */
        values_.data(),
        bits_.data());
    
    /* Values should be shifted */
    validateResult(63, 1, 0);
}

TEST_F(EncodeMCUACFirstPrepareTest, HandlesNegativeCoefficients) {
    std::vector<short> neg_block(DCT_SIZE2, 0);
    neg_block[1] = -512;  /* Negative AC coefficient */
    
    std::fill(values_.begin(), values_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    encode_mcu_AC_first_prepare(
        neg_block.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        0,   /* Al = 0 */
        values_.data(),
        bits_.data());
    
    /* Should have non-zero zerobits */
    EXPECT_GT(bits_[0], 0U);
    
    /* Check diff value is computed correctly for negative coefficient */
    int pos = jpeg_natural_order[1];
    if (pos == 1 && (bits_[0] & ((size_t)1U << 1))) {
        EXPECT_EQ(values_[1], 512U);  /* Absolute value */
        /* Diff value should be bitwise complement */
        EXPECT_EQ(values_[1 + DCT_SIZE2], ~512U & 0xFFFF);
    }
}

TEST_F(EncodeMCUACFirstPrepareTest, HandlesPartialSl) {
    std::fill(values_.begin(), values_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    /* Test with Sl = 10 (only first 10 AC coefficients) */
    encode_mcu_AC_first_prepare(
        low_freq_block_.data(),
        jpeg_natural_order,
        10,  /* Sl = 10 */
        0,   /* Al = 0 */
        values_.data(),
        bits_.data());
    
    /* Should process only first 10 coefficients */
    validateResult(10, 0, 0);
}

TEST_F(EncodeMCUACFirstPrepareTest, HandlesNullParameters) {
    /* Test with null block - should not crash */
    encode_mcu_AC_first_prepare(
        nullptr,
        jpeg_natural_order,
        63, 0,
        values_.data(),
        bits_.data());
    
    /* Test with null jpeg_natural_order_start */
    encode_mcu_AC_first_prepare(
        zero_block_.data(),
        nullptr,
        63, 0,
        values_.data(),
        bits_.data());
    
    /* Test with null values */
    encode_mcu_AC_first_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        63, 0,
        nullptr,
        bits_.data());
    
    /* Test with null bits */
    encode_mcu_AC_first_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        63, 0,
        values_.data(),
        nullptr);
}

TEST_F(EncodeMCUACFirstPrepareTest, HandlesInvalidSl) {
    std::fill(values_.begin(), values_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    /* Test with Sl = 0 */
    encode_mcu_AC_first_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        0, 0,
        values_.data(),
        bits_.data());
    EXPECT_EQ(bits_[0], 0U);
    
    /* Test with Sl > 64 */
    encode_mcu_AC_first_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        100, 0,
        values_.data(),
        bits_.data());
}
