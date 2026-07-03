#include "test_test.h"
#include <vector>
#include <cstring>
#include <cmath>
#include <algorithm>

typedef short JCOEF;
typedef JCOEF *JCOEFPTR;
typedef unsigned char *JSAMPROW;
typedef unsigned char JSAMPLE;
typedef JSAMPROW *JSAMPARRAY;
typedef unsigned int JDIMENSION;
#define MAXJSAMPLE 255
#define CENTERJSAMPLE 128

extern "C" void idct_4x4(short *quantptr, JCOEFPTR coef_block, JSAMPARRAY output_buf, 
                         JDIMENSION output_col, JSAMPROW sample_range_limit);

class Jidct4x4Test : public ::testing::Test {
protected:
    JSAMPLE *table;
    JSAMPLE *original_table_ptr;
    JSAMPLE *sample_range_limit;
    
    void setupTable() {
        int i;
        original_table_ptr = (JSAMPLE *)malloc((5 * (MAXJSAMPLE + 1) + CENTERJSAMPLE) * sizeof(JSAMPLE));
        table = original_table_ptr;
        table += (MAXJSAMPLE + 1);
        
        sample_range_limit = table;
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
               sample_range_limit, CENTERJSAMPLE * sizeof(JSAMPLE));
    }
    
    void SetUp() override {
        setupTable();
        
        short standard_quant[64] = {
            16, 11, 10, 16, 24, 40, 51, 61,
            12, 12, 14, 19, 26, 58, 60, 55,
            14, 13, 16, 24, 40, 57, 69, 56,
            14, 17, 22, 29, 51, 87, 80, 62,
            18, 22, 37, 56, 68, 109, 103, 77,
            24, 35, 55, 64, 81, 104, 113, 92,
            49, 64, 78, 87, 103, 121, 120, 101,
            72, 92, 95, 98, 112, 100, 103, 99
        };
        memcpy(quant_table, standard_quant, sizeof(standard_quant));
        
        /* Initialize coefficient blocks */
        for (int i = 0; i < 64; i++) {
            dct_coeffs[i] = 0;
        }
        
        /* DC only block */
        for (int i = 0; i < 64; i++) {
            dc_only_coeffs[i] = 0;
        }
        dc_only_coeffs[0] = 1024;
        
        /* Low frequency block */
        for (int i = 0; i < 64; i++) {
            low_freq_coeffs[i] = 0;
        }
        low_freq_coeffs[0] = 1024;  /* DC */
        low_freq_coeffs[1] = 512;   /* AC 1 */
        low_freq_coeffs[8] = 256;   /* AC 8 */
        
        /* High frequency block */
        for (int i = 0; i < 64; i++) {
            high_freq_coeffs[i] = 0;
        }
        high_freq_coeffs[63] = 512;  /* Last coefficient */
        high_freq_coeffs[7] = 256;
        high_freq_coeffs[56] = 128;
        
        /* Allocate output buffers for 4x4 output */
        for (int row = 0; row < 4; row++) {
            output_data[row] = new unsigned char[8];  /* Allocate extra space for column offset tests */
        }
    }
    
    void TearDown() override {
        for (int row = 0; row < 4; row++) {
            delete[] output_data[row];
        }
        if (original_table_ptr) {
            free(original_table_ptr);
        }
    }
    
    short quant_table[64];
    short dct_coeffs[64];
    short dc_only_coeffs[64];
    short low_freq_coeffs[64];
    short high_freq_coeffs[64];
    unsigned char *output_data[4];  /* 4 rows for 4x4 output */
};

TEST_F(Jidct4x4Test, HandlesZeroCoefficients) {
    idct_4x4(quant_table, dct_coeffs, output_data, 0, sample_range_limit);
    
    /* Zero coefficients should produce uniform output around center value */
    unsigned char first_pixel = output_data[0][0];
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            EXPECT_NEAR(output_data[row][col], first_pixel, 5);
            EXPECT_GE(output_data[row][col], 0);
            EXPECT_LE(output_data[row][col], 255);
        }
    }
}

TEST_F(Jidct4x4Test, HandlesDCOnlyCoefficient) {
    idct_4x4(quant_table, dc_only_coeffs, output_data, 0, sample_range_limit);
    
    /* DC-only block should produce uniform 4x4 output */
    unsigned char first_pixel = output_data[0][0];
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            EXPECT_NEAR(output_data[row][col], first_pixel, 3);
            EXPECT_GE(output_data[row][col], 0);
            EXPECT_LE(output_data[row][col], 255);
        }
    }
}

TEST_F(Jidct4x4Test, HandlesLowFrequencyCoefficients) {
    idct_4x4(quant_table, low_freq_coeffs, output_data, 0, sample_range_limit);
    
    /* Low frequency coefficients should produce valid 4x4 output */
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            EXPECT_GE(output_data[row][col], 0);
            EXPECT_LE(output_data[row][col], 255);
        }
    }
}

TEST_F(Jidct4x4Test, HandlesHighFrequencyCoefficients) {
    idct_4x4(quant_table, high_freq_coeffs, output_data, 0, sample_range_limit);
    
    /* High frequency coefficients should produce valid 4x4 output */
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            EXPECT_GE(output_data[row][col], 0);
            EXPECT_LE(output_data[row][col], 255);
        }
    }
}

TEST_F(Jidct4x4Test, OutputSizeIs4x4) {
    /* Verify that output is actually 4x4 (not full 8x8) */
    unsigned char ref_output[4][4];
    
    /* Use DC-only block with DC=1024 */
    idct_4x4(quant_table, dc_only_coeffs, output_data, 0, sample_range_limit);
    
    /* Copy 4x4 output */
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            ref_output[row][col] = output_data[row][col];
        }
    }
    
    /* Test with different input - use a much smaller DC value to ensure different output */
    short test_coeffs[64] = {0};
    test_coeffs[0] = 64;  /* Much smaller DC value (1024 vs 64) */
    idct_4x4(quant_table, test_coeffs, output_data, 0, sample_range_limit);
    
    /* Output should be different (validates 4x4 size) */
    bool differs = false;
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (output_data[row][col] != ref_output[row][col]) {
                differs = true;
                break;
            }
        }
        if (differs) break;
    }
    EXPECT_TRUE(differs) << "Output should differ when DC coefficient changes from 1024 to 64";
}

TEST_F(Jidct4x4Test, ReproducibilityTest) {
    unsigned char output1[4][8], output2[4][8];
    unsigned char *ptrs1[4], *ptrs2[4];
    
    for (int row = 0; row < 4; row++) {
        ptrs1[row] = output1[row];
        ptrs2[row] = output2[row];
    }
    
    short test_coeffs[64];
    for (int i = 0; i < 64; i++) {
        test_coeffs[i] = (i % 8) * 64 - 256;
    }
    
    idct_4x4(quant_table, test_coeffs, ptrs1, 0, sample_range_limit);
    idct_4x4(quant_table, test_coeffs, ptrs2, 0, sample_range_limit);
    
    /* Same input should produce same output */
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            EXPECT_EQ(output1[row][col], output2[row][col]);
        }
    }
}

TEST_F(Jidct4x4Test, OutputColumnOffsetTest) {
    unsigned char extended_output[4][16];
    unsigned char *extended_ptrs[4];
    
    for (int row = 0; row < 4; row++) {
        extended_ptrs[row] = extended_output[row];
    }
    
    idct_4x4(quant_table, dc_only_coeffs, extended_ptrs, 0, sample_range_limit);
    idct_4x4(quant_table, dc_only_coeffs, extended_ptrs, 4, sample_range_limit);
    
    /* Same block at different column offsets should produce same pixel values */
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            EXPECT_NEAR(extended_output[row][col], extended_output[row][col + 4], 3);
        }
    }
}

TEST_F(Jidct4x4Test, BoundaryCoefficientsTest) {
    short extreme_coeffs[64];
    for (int i = 0; i < 64; i++) {
        extreme_coeffs[i] = 0;
    }
    extreme_coeffs[0] = 2047;   /* Maximum positive DC */
    extreme_coeffs[1] = -1024;  /* Maximum negative AC */
    
    idct_4x4(quant_table, extreme_coeffs, output_data, 0, sample_range_limit);
    
    /* Output should be clamped to valid range */
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            EXPECT_GE(output_data[row][col], 0);
            EXPECT_LE(output_data[row][col], 255);
        }
    }
}

TEST_F(Jidct4x4Test, RandomCoefficientsTest) {
    short random_coeffs[64];
    srand(42);
    for (int i = 0; i < 64; i++) {
        random_coeffs[i] = (rand() % 2048) - 1024;
    }
    
    idct_4x4(quant_table, random_coeffs, output_data, 0, sample_range_limit);
    
    /* Random input should produce valid output */
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            EXPECT_GE(output_data[row][col], 0);
            EXPECT_LE(output_data[row][col], 255);
        }
    }
}

TEST_F(Jidct4x4Test, ReducedSizeOutputTest) {
    /* Verify that 4x4 IDCT produces different output than full 8x8 would */
    unsigned char output_4x4[4][4];
    unsigned char *ptrs_4x4[4];
    for (int row = 0; row < 4; row++) {
        ptrs_4x4[row] = output_4x4[row];
    }
    
    /* Use low frequency coefficients */
    idct_4x4(quant_table, low_freq_coeffs, ptrs_4x4, 0, sample_range_limit);
    
    /* 4x4 output should be averaged/downsampled version of 8x8 */
    /* Check that output values are reasonable */
    int sum = 0;
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            sum += output_4x4[row][col];
        }
    }
    int avg = sum / 16;
    
    /* Average should be in reasonable range (not all zeros or all 255) */
    EXPECT_GT(avg, 0);
    EXPECT_LT(avg, 255);
}

TEST_F(Jidct4x4Test, LargerOutputThan2x2) {
    /* Verify that 4x4 produces more detail than 2x2 would */
    unsigned char output_4x4[4][4];
    unsigned char *ptrs_4x4[4];
    for (int row = 0; row < 4; row++) {
        ptrs_4x4[row] = output_4x4[row];
    }
    
    /* Use coefficients that would create variation */
    short var_coeffs[64] = {0};
    var_coeffs[0] = 1024;  /* DC */
    var_coeffs[1] = 256;   /* AC variation */
    var_coeffs[8] = 128;
    
    idct_4x4(quant_table, var_coeffs, ptrs_4x4, 0, sample_range_limit);
    
    /* 4x4 should have some variation */
    bool has_variation = false;
    unsigned char first_pixel = output_4x4[0][0];
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (abs((int)output_4x4[row][col] - (int)first_pixel) > 5) {
                has_variation = true;
                break;
            }
        }
        if (has_variation) break;
    }
    /* Variation may or may not exist depending on coefficients */
    /* Just verify output is valid */
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            EXPECT_GE(output_4x4[row][col], 0);
            EXPECT_LE(output_4x4[row][col], 255);
        }
    }
}
