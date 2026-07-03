#include "test_test.h"
#include <vector>
#include <cstring>
#include <cstdlib>
#include <algorithm>

typedef short JCOEF;
typedef JCOEF *JCOEFPTR;
typedef unsigned char JOCTET;

/* Huffman table structure */
typedef struct {
    unsigned int ehufco[256];     /* code for each symbol */
    char ehufsi[256];             /* length of code for each symbol */
} c_derived_tbl;

#define DCTSIZE 8
#define DCTSIZE2 64

extern "C" size_t huff_encode_one_block(JCOEFPTR block, int last_dc_val,
                                       c_derived_tbl *dctbl, c_derived_tbl *actbl,
                                       JOCTET *output_buffer, size_t output_size);

class HuffEncodeTest : public ::testing::Test {
protected:
    static constexpr int DCT_SIZE = 8;
    static constexpr int DCT_SIZE2 = DCT_SIZE * DCT_SIZE;
    static constexpr size_t MAX_OUTPUT_SIZE = 512;  /* Max encoded size per block */
    
    void SetUp() override {
        output_buffer_.resize(MAX_OUTPUT_SIZE);
        
        /* Initialize standard DC Huffman table */
        initStandardDCTable();
        
        /* Initialize standard AC Huffman table */
        initStandardACTable();
        
        /* Initialize test coefficient blocks */
        initTestBlocks();
    }
    
    void TearDown() override {
    }
    
    /* Initialize standard DC Huffman table (luminance) */
    void initStandardDCTable() {
        /* Standard JPEG DC luminance Huffman table codes */
        /* This is a simplified table - actual JPEG uses more complex encoding */
        memset(&dc_table_, 0, sizeof(dc_table_));
        
        /* Simple DC codes: symbol value is number of bits */
        for (int i = 0; i < 12; i++) {
            /* Generate simple codes: code = i+1, size = i+2 */
            dc_table_.ehufco[i] = (1 << (i+1)) - 1;  /* Unary code */
            dc_table_.ehufsi[i] = i + 2;
        }
    }
    
    /* Initialize standard AC Huffman table (luminance) */
    void initStandardACTable() {
        memset(&ac_table_, 0, sizeof(ac_table_));
        
        /* Standard JPEG AC table has codes for run/size combinations */
        /* EOB (End of Block) - RS = 0x00 */
        ac_table_.ehufco[0] = 0x0000;
        ac_table_.ehufsi[0] = 4;
        
        /* ZRL (Zero Run Length) - RS = 0xF0 */
        ac_table_.ehufco[0xF0] = 0x00F0;
        ac_table_.ehufsi[0xF0] = 11;
        
        /* Generate simple codes for common run/size combinations */
        for (int rs = 1; rs < 256; rs++) {
            if (rs != 0xF0) {
                int run = (rs >> 4) & 0x0F;
                int size = rs & 0x0F;
                if (size > 0 && size <= 10) {
                    /* Simple encoding: code = rs, size = 8 + (run * 2) + size */
                    ac_table_.ehufco[rs] = rs;
                    ac_table_.ehufsi[rs] = 8 + (run * 2) + size;
                }
            }
        }
    }
    
    void initTestBlocks() {
        /* Zero block */
        zero_block_.resize(DCT_SIZE2);
        std::fill(zero_block_.begin(), zero_block_.end(), 0);
        
        /* DC only block */
        dc_only_block_.resize(DCT_SIZE2);
        std::fill(dc_only_block_.begin(), dc_only_block_.end(), 0);
        dc_only_block_[0] = 1024;
        
        /* Low frequency block */
        low_freq_block_.resize(DCT_SIZE2);
        std::fill(low_freq_block_.begin(), low_freq_block_.end(), 0);
        low_freq_block_[0] = 1024;  /* DC */
        low_freq_block_[1] = 512;   /* AC 1 */
        low_freq_block_[8] = 256;   /* AC 8 */
        
        /* High frequency block */
        high_freq_block_.resize(DCT_SIZE2);
        std::fill(high_freq_block_.begin(), high_freq_block_.end(), 0);
        high_freq_block_[63] = 128; /* Last coefficient */
        high_freq_block_[7] = 256;
        high_freq_block_[56] = 192;
        
        /* Random block */
        random_block_.resize(DCT_SIZE2);
        srand(42);  /* Fixed seed for reproducibility */
        for (int i = 0; i < DCT_SIZE2; i++) {
            random_block_[i] = (rand() % 2048) - 1024;
        }
        
        /* Sparse block (few non-zero coefficients) */
        sparse_block_.resize(DCT_SIZE2);
        std::fill(sparse_block_.begin(), sparse_block_.end(), 0);
        sparse_block_[0] = 1024;
        sparse_block_[10] = 128;
        sparse_block_[20] = 64;
    }
    
    std::vector<JOCTET> output_buffer_;
    c_derived_tbl dc_table_;
    c_derived_tbl ac_table_;
    
    std::vector<short> zero_block_;
    std::vector<short> dc_only_block_;
    std::vector<short> low_freq_block_;
    std::vector<short> high_freq_block_;
    std::vector<short> random_block_;
    std::vector<short> sparse_block_;
};

TEST_F(HuffEncodeTest, HandlesZeroBlock) {
    size_t result = huff_encode_one_block(
        zero_block_.data(), 0,
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    
    /* Zero block should encode to small size (just DC=0 + EOB) */
    EXPECT_GT(result, 0);
    EXPECT_LT(result, 32);  /* Should be small */
}

TEST_F(HuffEncodeTest, HandlesDCOnlyBlock) {
    size_t result = huff_encode_one_block(
        dc_only_block_.data(), 0,
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    
    /* DC-only block should encode (DC difference + EOB) */
    EXPECT_GT(result, 0);
    EXPECT_LT(result, 64);
}

TEST_F(HuffEncodeTest, HandlesLowFrequencyBlock) {
    size_t result = huff_encode_one_block(
        low_freq_block_.data(), 0,
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    
    /* Low frequency block should encode successfully */
    EXPECT_GT(result, 0);
    EXPECT_LT(result, MAX_OUTPUT_SIZE);
}

TEST_F(HuffEncodeTest, HandlesHighFrequencyBlock) {
    size_t result = huff_encode_one_block(
        high_freq_block_.data(), 0,
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    
    /* High frequency block should encode successfully */
    EXPECT_GT(result, 0);
    EXPECT_LT(result, MAX_OUTPUT_SIZE);
}

TEST_F(HuffEncodeTest, HandlesRandomBlock) {
    size_t result = huff_encode_one_block(
        random_block_.data(), 0,
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    
    /* Random block should encode successfully */
    EXPECT_GT(result, 0);
    EXPECT_LT(result, MAX_OUTPUT_SIZE);
}

TEST_F(HuffEncodeTest, HandlesSparseBlock) {
    size_t result = huff_encode_one_block(
        sparse_block_.data(), 0,
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    
    /* Sparse block should encode to relatively small size */
    EXPECT_GT(result, 0);
    EXPECT_LT(result, MAX_OUTPUT_SIZE);
}

TEST_F(HuffEncodeTest, HandlesDCDifference) {
    /* Test with non-zero last_dc_val */
    size_t result1 = huff_encode_one_block(
        dc_only_block_.data(), 0,
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    
    std::vector<JOCTET> output1(output_buffer_.begin(), output_buffer_.begin() + result1);
    
    size_t result2 = huff_encode_one_block(
        dc_only_block_.data(), 512,  /* Different last_dc_val */
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    
    /* DC difference should affect encoding */
    EXPECT_GT(result2, 0);
    /* Results may differ due to different DC difference */
}

TEST_F(HuffEncodeTest, HandlesNullParameters) {
    /* Test null block pointer */
    size_t result = huff_encode_one_block(
        nullptr, 0, &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    EXPECT_EQ(result, 0);
    
    /* Test null DC table */
    result = huff_encode_one_block(
        zero_block_.data(), 0, nullptr, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    EXPECT_EQ(result, 0);
    
    /* Test null AC table */
    result = huff_encode_one_block(
        zero_block_.data(), 0, &dc_table_, nullptr,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    EXPECT_EQ(result, 0);
    
    /* Test null output buffer */
    result = huff_encode_one_block(
        zero_block_.data(), 0, &dc_table_, &ac_table_,
        nullptr, MAX_OUTPUT_SIZE);
    EXPECT_EQ(result, 0);
    
    /* Test zero output size */
    result = huff_encode_one_block(
        zero_block_.data(), 0, &dc_table_, &ac_table_,
        output_buffer_.data(), 0);
    EXPECT_EQ(result, 0);
}

TEST_F(HuffEncodeTest, HandlesIdenticalInputs) {
    std::vector<JOCTET> output1(MAX_OUTPUT_SIZE);
    std::vector<JOCTET> output2(MAX_OUTPUT_SIZE);
    
    size_t result1 = huff_encode_one_block(
        zero_block_.data(), 0,
        &dc_table_, &ac_table_,
        output1.data(), MAX_OUTPUT_SIZE);
    
    size_t result2 = huff_encode_one_block(
        zero_block_.data(), 0,
        &dc_table_, &ac_table_,
        output2.data(), MAX_OUTPUT_SIZE);
    
    /* Identical inputs should produce identical outputs */
    EXPECT_EQ(result1, result2);
    EXPECT_EQ(0, memcmp(output1.data(), output2.data(), result1));
}

TEST_F(HuffEncodeTest, HandlesDifferentInputs) {
    std::vector<JOCTET> output1(MAX_OUTPUT_SIZE);
    std::vector<JOCTET> output2(MAX_OUTPUT_SIZE);
    
    size_t result1 = huff_encode_one_block(
        zero_block_.data(), 0,
        &dc_table_, &ac_table_,
        output1.data(), MAX_OUTPUT_SIZE);
    
    size_t result2 = huff_encode_one_block(
        dc_only_block_.data(), 0,
        &dc_table_, &ac_table_,
        output2.data(), MAX_OUTPUT_SIZE);
    
    /* Different inputs should produce different outputs */
    EXPECT_GT(result1, 0);
    EXPECT_GT(result2, 0);
    /* Outputs should differ (at least in size or content) */
    bool differs = (result1 != result2) || 
                   (memcmp(output1.data(), output2.data(), std::min(result1, result2)) != 0);
    EXPECT_TRUE(differs);
}

TEST_F(HuffEncodeTest, HandlesBoundaryCoefficients) {
    /* Test with maximum DC value */
    std::vector<short> max_dc_block(DCT_SIZE2, 0);
    max_dc_block[0] = 1023;  /* Max positive DC */
    
    size_t result = huff_encode_one_block(
        max_dc_block.data(), 0,
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    EXPECT_GT(result, 0);
    
    /* Test with minimum DC value */
    max_dc_block[0] = -1024;  /* Min negative DC */
    result = huff_encode_one_block(
        max_dc_block.data(), 0,
        &dc_table_, &ac_table_,
        output_buffer_.data(), MAX_OUTPUT_SIZE);
    EXPECT_GT(result, 0);
}
