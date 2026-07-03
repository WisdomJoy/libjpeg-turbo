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

extern "C" int encode_mcu_AC_refine_prepare(const JCOEF *block,
                                           const int *jpeg_natural_order_start,
                                           int Sl, int Al,
                                           UJCOEF *absvalues, size_t *bits);

static void BM_JpegEncodeMCUACRefinePrepare(benchmark::State& state) {
    const int num_blocks = state.range(0);
    const int Sl = 63;  /* Process all AC coefficients */
    const int Al = 0;   /* No point transform */
    
    /* Allocate memory for blocks and output arrays */
    std::vector<short> dct_blocks(num_blocks * DCTSIZE2);
    std::vector<UJCOEF> absvalues(num_blocks * DCTSIZE2);
    
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || (defined(__SIZEOF_SIZE_T__) && __SIZEOF_SIZE_T__ == 8)
    std::vector<size_t> bits(num_blocks * 2);  /* zerobits, signbits */
#else
    std::vector<size_t> bits(num_blocks * 4);  /* zerobits (first 32), zerobits (last 32), signbits (first 32), signbits (last 32) */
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
            encode_mcu_AC_refine_prepare(
                &dct_blocks[block * DCTSIZE2],
                jpeg_natural_order,
                Sl,
                Al,
                &absvalues[block * DCTSIZE2],
                &bits[block * (sizeof(size_t) == 8 ? 2 : 4)]);
        }
        benchmark::DoNotOptimize(absvalues.data());
        benchmark::DoNotOptimize(bits.data());
    }
    
    state.SetItemsProcessed(static_cast<int64_t>(state.iterations()) * num_blocks);
    state.SetBytesProcessed(static_cast<int64_t>(state.iterations()) * num_blocks * 
                           DCTSIZE2 * sizeof(short));
}

BENCHMARK(BM_JpegEncodeMCUACRefinePrepare)
    ->Name("encode_mcu_AC_refine_prepare")
    ->RangeMultiplier(4)
    ->Range(64, 4096)
    ->Unit(benchmark::kNanosecond)
    ->Iterations(100)
    ->Repetitions(3);
