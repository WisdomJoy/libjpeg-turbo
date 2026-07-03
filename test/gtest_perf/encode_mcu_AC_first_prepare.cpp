#include "perf_test.h"
#include <vector>
#include <cstdlib>
#include <cstring>

typedef short JCOEF;
typedef unsigned short UJCOEF;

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

static void BM_JpegEncodeMCUACFirstPrepare(benchmark::State& state) {
    const int num_blocks = state.range(0);
    const int Sl = 63;  /* Process all AC coefficients */
    const int Al = 0;   /* No point transform */
    
    /* Allocate memory for blocks and output arrays */
    std::vector<short> dct_blocks(num_blocks * DCTSIZE2);
    std::vector<UJCOEF> values(num_blocks * DCTSIZE2 * 2);
    
#if SIZEOF_SIZE_T == 8
    std::vector<size_t> bits(num_blocks * 1);
#else
    std::vector<size_t> bits(num_blocks * 2);
#endif
    
    /* Generate test coefficient blocks */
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
            encode_mcu_AC_first_prepare(
                &dct_blocks[block * DCTSIZE2],
                jpeg_natural_order,
                Sl,
                Al,
                &values[block * DCTSIZE2 * 2],
                &bits[block * (sizeof(size_t) == 8 ? 1 : 2)]);
        }
        benchmark::DoNotOptimize(values.data());
        benchmark::DoNotOptimize(bits.data());
    }
    
    state.SetItemsProcessed(static_cast<int64_t>(state.iterations()) * num_blocks);
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * num_blocks * 
                           DCTSIZE2 * sizeof(short));
}

BENCHMARK(BM_JpegEncodeMCUACFirstPrepare)
    ->Name("encode_mcu_AC_first_prepare")
    ->RangeMultiplier(4)
    ->Range(64, 4096)
    ->Unit(benchmark::kNanosecond)
    ->Iterations(100)
    ->Repetitions(3);
