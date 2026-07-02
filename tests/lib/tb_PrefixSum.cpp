#include "VPrefixSum.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>

static int test_count = 0;
static int fail_count = 0;

// Default parameter N=32
static const int N = 32;

static void check(VPrefixSum* dut, uint32_t input) {
    dut->IN_data = input;
    dut->eval();

    int sum = 0;
    for (int i = 0; i < N; i++) {
        sum += (input >> i) & 1;
        int actual = dut->OUT_psum[i];
        test_count++;
        if (actual != sum) {
            fprintf(stderr, "FAIL: PrefixSum(0x%08x)[%d] = %d, expected %d\n",
                    input, i, actual, sum);
            fail_count++;
        }
    }
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    VPrefixSum* dut = new VPrefixSum;

    // Edge cases
    check(dut, 0x00000000);
    check(dut, 0xFFFFFFFF);
    check(dut, 0x00000001);
    check(dut, 0x80000000);
    check(dut, 0x55555555);
    check(dut, 0xAAAAAAAA);

    // Single bits
    for (int i = 0; i < 32; i++)
        check(dut, 1u << i);

    // Random patterns
    srand(42);
    for (int i = 0; i < 500; i++) {
        uint32_t val = ((uint32_t)rand() << 16) | (uint32_t)rand();
        check(dut, val);
    }

    dut->final();
    delete dut;

    if (fail_count == 0) {
        printf("PASSED (%d tests)\n", test_count);
        return 0;
    } else {
        printf("FAILED (%d/%d tests failed)\n", fail_count, test_count);
        return 1;
    }
}
