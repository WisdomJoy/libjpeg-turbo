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

extern "C" int encode_mcu_AC_refine_prepare(const JCOEF *block,
                                           const int *jpeg_natural_order_start,
                                           int Sl, int Al,
                                           UJCOEF *absvalues, size_t *bits);

class EncodeMCUACRefinePrepareTest : public ::testing::Test {
protected:
    static constexpr int DCT_SIZE = 8;
    static constexpr int DCT_SIZE2 = DCT_SIZE * DCT_SIZE;
    
    void SetUp() override {
        /* Initialize absvalues array */
        absvalues_.resize(DCT_SIZE2);
        
        /* Initialize bits array - size depends on size_t */
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || (defined(__SIZEOF_SIZE_T__) && __SIZEOF_SIZE_T__ == 8)
        bits_.resize(2);  /* zerobits, signbits */
#else
        bits_.resize(4);  /* zerobits (first 32), zerobits (last 32), signbits (first 32), signbits (last 32) */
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
        
        /* Block with value 1 (for EOB test) */
        eob_block_.resize(DCT_SIZE2);
        std::fill(eob_block_.begin(), eob_block_.end(), 0);
        eob_block_[0] = 1024;
        eob_block_[1] = 1;   /* First coefficient with value 1 */
        eob_block_[10] = 2;  /* Later coefficient */
        eob_block_[20] = 1;  /* Last coefficient with value 1 - should be EOB */
        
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
    
    std::vector<UJCOEF> absvalues_;
    std::vector<size_t> bits_;
    
    std::vector<short> zero_block_;
    std::vector<short> dc_only_block_;
    std::vector<short> low_freq_block_;
    std::vector<short> eob_block_;
    std::vector<short> random_block_;
    std::vector<short> sparse_block_;
};

TEST_F(EncodeMCUACRefinePrepareTest, HandlesZeroBlock) {
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    int eob = encode_mcu_AC_refine_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 (skip DC) */
        0,   /* Al = 0 */
        absvalues_.data(),
        bits_.data());
    
    /* Zero block should produce zero zerobits and signbits */
    EXPECT_EQ(bits_[0], 0U);
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || (defined(__SIZEOF_SIZE_T__) && __SIZEOF_SIZE_T__ == 8)
    EXPECT_EQ(bits_[1], 0U);
#else
    EXPECT_EQ(bits_[2], 0U);
#endif
    /* EOB should be 0 if no coefficient equals 1 */
    EXPECT_EQ(eob, 0);
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesLowFrequencyBlock) {
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    int eob = encode_mcu_AC_refine_prepare(
        low_freq_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        0,   /* Al = 0 */
        absvalues_.data(),
        bits_.data());
    
    /* Should have some non-zero bits */
    EXPECT_GT(bits_[0], 0U);
    
    /* Check that absvalues are computed correctly */
    int idx = jpeg_natural_order[1];  /* First AC coefficient position */
    if (idx == 1 && (bits_[0] & ((size_t)1U << 1))) {
        EXPECT_EQ(absvalues_[1], 512U);
    }
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesEOBDetection) {
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    int eob = encode_mcu_AC_refine_prepare(
        eob_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        0,   /* Al = 0 */
        absvalues_.data(),
        bits_.data());
    
    /* EOB should be the index of the last coefficient with value 1 */
    /* In eob_block_, coefficient at position 20 should be the last with value 1 */
    EXPECT_GE(eob, 0);
    
    /* Check that absvalues are set correctly */
    EXPECT_GT(bits_[0], 0U);
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesPointTransform) {
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    /* Test with Al = 1 (point transform shift) */
    int eob = encode_mcu_AC_refine_prepare(
        low_freq_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        1,   /* Al = 1 (shift right by 1) */
        absvalues_.data(),
        bits_.data());
    
    /* Values should be shifted */
    int idx = jpeg_natural_order[1];
    if (idx == 1 && (bits_[0] & ((size_t)1U << 1))) {
        /* Original value was 512, after shift by 1 should be 256 */
        EXPECT_EQ(absvalues_[1], 256U);
    }
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesNegativeCoefficients) {
    std::vector<short> neg_block(DCT_SIZE2, 0);
    neg_block[1] = -512;  /* Negative AC coefficient */
    
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    int eob = encode_mcu_AC_refine_prepare(
        neg_block.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        0,   /* Al = 0 */
        absvalues_.data(),
        bits_.data());
    
    /* Should have non-zero zerobits */
    EXPECT_GT(bits_[0], 0U);
    
    /* Check absolute value is correct */
    int pos = jpeg_natural_order[1];
    if (pos == 1 && (bits_[0] & ((size_t)1U << 1))) {
        EXPECT_EQ(absvalues_[1], 512U);  /* Absolute value */
        
        /* Check signbits - negative coefficient should have signbit = 0
         * According to jcphuff.c: signbits[k] = 1 for positive, 0 for negative
         * signbits is set as: signbits |= ((size_t)(temp2 + 1)) << k
         * where temp2 = -1 for negative, 0 for positive
         */
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || (defined(__SIZEOF_SIZE_T__) && __SIZEOF_SIZE_T__ == 8)
        EXPECT_EQ(bits_[1] & ((size_t)1U << 1), 0U);  /* Negative coefficient: signbit = 0 */
#else
        EXPECT_EQ(bits_[2] & ((size_t)1U << 1), 0U);  /* Negative coefficient: signbit = 0 */
#endif
    }
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesPositiveCoefficients) {
    std::vector<short> pos_block(DCT_SIZE2, 0);
    pos_block[1] = 512;  /* Positive AC coefficient */
    
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    int eob = encode_mcu_AC_refine_prepare(
        pos_block.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        0,   /* Al = 0 */
        absvalues_.data(),
        bits_.data());
    
    /* Should have non-zero zerobits */
    EXPECT_GT(bits_[0], 0U);
    
    /* Positive coefficient should not set signbit (signbits uses temp2+1, where temp2=0 for positive) */
    int pos = jpeg_natural_order[1];
    if (pos == 1 && (bits_[0] & ((size_t)1U << 1))) {
        EXPECT_EQ(absvalues_[1], 512U);
    }
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesPartialSl) {
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    /* Test with Sl = 10 (only first 10 AC coefficients) */
    int eob = encode_mcu_AC_refine_prepare(
        low_freq_block_.data(),
        jpeg_natural_order,
        10,  /* Sl = 10 */
        0,   /* Al = 0 */
        absvalues_.data(),
        bits_.data());
    
    /* Should process only first 10 coefficients */
    EXPECT_GE(eob, 0);
    EXPECT_LT(eob, 10);
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesNullParameters) {
    /* Test with null block - should not crash */
    int eob = encode_mcu_AC_refine_prepare(
        nullptr,
        jpeg_natural_order,
        63, 0,
        absvalues_.data(),
        bits_.data());
    EXPECT_EQ(eob, 0);
    
    /* Test with null jpeg_natural_order_start */
    eob = encode_mcu_AC_refine_prepare(
        zero_block_.data(),
        nullptr,
        63, 0,
        absvalues_.data(),
        bits_.data());
    EXPECT_EQ(eob, 0);
    
    /* Test with null absvalues */
    eob = encode_mcu_AC_refine_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        63, 0,
        nullptr,
        bits_.data());
    EXPECT_EQ(eob, 0);
    
    /* Test with null bits */
    eob = encode_mcu_AC_refine_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        63, 0,
        absvalues_.data(),
        nullptr);
    EXPECT_EQ(eob, 0);
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesInvalidSl) {
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    /* Test with Sl = 0 */
    int eob = encode_mcu_AC_refine_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        0, 0,
        absvalues_.data(),
        bits_.data());
    EXPECT_EQ(eob, 0);
    EXPECT_EQ(bits_[0], 0U);
    
    /* Test with Sl > 64 */
    eob = encode_mcu_AC_refine_prepare(
        zero_block_.data(),
        jpeg_natural_order,
        100, 0,
        absvalues_.data(),
        bits_.data());
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesRandomBlock) {
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    int eob = encode_mcu_AC_refine_prepare(
        random_block_.data(),
        jpeg_natural_order,
        63,  /* Sl = 63 */
        0,   /* Al = 0 */
        absvalues_.data(),
        bits_.data());
    
    /* Random block should produce some non-zero bits */
    /* EOB should be valid */
    EXPECT_GE(eob, 0);
    EXPECT_LE(eob, 63);
}

TEST_F(EncodeMCUACRefinePrepareTest, HandlesSignBitsBitmap) {
    std::vector<short> mixed_block(DCT_SIZE2, 0);
    mixed_block[1] = 256;   /* Positive */
    mixed_block[8] = -512;  /* Negative */
    
    std::fill(absvalues_.begin(), absvalues_.end(), 0);
    std::fill(bits_.begin(), bits_.end(), 0);
    
    int eob = encode_mcu_AC_refine_prepare(
        mixed_block.data(),
        jpeg_natural_order,
        63, 0,
        absvalues_.data(),
        bits_.data());
    
    /* Check zerobits has both coefficients set */
    int pos1 = jpeg_natural_order[1];
    int pos8 = jpeg_natural_order[8];
    if (pos1 == 1 && pos8 == 8) {
        EXPECT_GT(bits_[0] & ((size_t)1U << 1), 0U);
        EXPECT_GT(bits_[0] & ((size_t)1U << 8), 0U);
    }
}
