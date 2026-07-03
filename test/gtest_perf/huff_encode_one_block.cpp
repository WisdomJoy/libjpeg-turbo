#include "perf_test.h"
#include <vector>
#include <cstdlib>
#include <cstring>

typedef short JCOEF;
typedef JCOEF *JCOEFPTR;
typedef unsigned char JOCTET;

/* Huffman table structure */
typedef struct {
    unsigned int ehufco[256];     /* code for each symbol */
    char ehufsi[256];             /* length of code for each symbol */
} c_derived_tbl;

#define DCTSIZE2 64
#define MAX_OUTPUT_SIZE 512

extern "C" size_t huff_encode_one_block(JCOEFPTR block, int last_dc_val,
                                       c_derived_tbl *dctbl, c_derived_tbl *actbl,
                                       JOCTET *output_buffer, size_t output_size);

/* Initialize standard DC Huffman table */
static void initDCTable(c_derived_tbl *table) {
    memset(table, 0, sizeof(c_derived_tbl));
    for (int i = 0; i < 12; i++) {
        table->ehufco[i] = (1 << (i+1)) - 1;
        table->ehufsi[i] = i + 2;
    }
}

/* Initialize standard AC Huffman table */
static void initACTable(c_derived_tbl *table) {
    memset(table, 0, sizeof(c_derived_tbl));
    table->ehufco[0] = 0x0000;
    table->ehufsi[0] = 4;
    table->ehufco[0xF0] = 0x00F0;
    table->ehufsi[0xF0] = 11;
    
    for (int rs = 1; rs < 256; rs++) {
        if (rs != 0xF0) {
            int run = (rs >> 4) & 0x0F;
            int size = rs & 0x0F;
            if (size > 0 && size <= 10) {
                table->ehufco[rs] = rs;
                table->ehufsi[rs] = 8 + (run * 2) + size;
            }
        }
    }
}

static void BM_JpegHuffEncode(benchmark::State& state) {
    const int num_blocks = state.range(0);
    
    /* Initialize Huffman tables */
    c_derived_tbl dc_table, ac_table;
    initDCTable(&dc_table);
    initACTable(&ac_table);
    
    /* Generate test coefficient blocks */
    std::vector<short> dct_blocks(num_blocks * DCTSIZE2);
    std::vector<JOCTET> output_buffers(num_blocks * MAX_OUTPUT_SIZE);
    
    srand(42);
    for (int block = 0; block < num_blocks; block++) {
        for (int i = 0; i < DCTSIZE2; i++) {
            /* Generate realistic DCT coefficients */
            dct_blocks[block * DCTSIZE2 + i] = (rand() % 2048) - 1024;
        }
        /* Ensure DC coefficient is non-zero */
        dct_blocks[block * DCTSIZE2] = (rand() % 1024) - 512;
    }
    
    for (auto _ : state) {
        for (int block = 0; block < num_blocks; block++) {
            huff_encode_one_block(
                &dct_blocks[block * DCTSIZE2],
                0,  /* last_dc_val */
                &dc_table,
                &ac_table,
                &output_buffers[block * MAX_OUTPUT_SIZE],
                MAX_OUTPUT_SIZE);
        }
        benchmark::DoNotOptimize(output_buffers.data());
    }
    
    state.SetItemsProcessed(static_cast<int64_t>(state.iterations()) * num_blocks);
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * num_blocks * 
                           DCTSIZE2 * sizeof(short));
}

BENCHMARK(BM_JpegHuffEncode)
    ->Name("huff_encode_one_block")
    ->RangeMultiplier(4)
    ->Range(64, 4096)
    ->Unit(benchmark::kNanosecond)
    ->Iterations(100)
    ->Repetitions(3);
