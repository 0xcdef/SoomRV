#include "VPrefixRed.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>

static int test_count = 0;
static int fail_count = 0;

// Default: N=32, FUNC=0 (OR), START=0
static const int N = 32;

static void check(VPrefixRed* dut, uint32_t input) {
    dut->IN_data = input;
    dut->eval();

    uint32_t actual = dut->OUT_pval;
    // Compute expected prefix-OR (FUNC=0, START=0)
    uint32_t expected = 0;
    int red = 0; // START=0
    for (int i = 0; i < N; i++) {
        red = red | ((input >> i) & 1);
        expected |= ((uint32_t)red << i);
    }

    test_count++;
    if (actual != expected) {
        fprintf(stderr, "FAIL: PrefixRed(0x%08x) = 0x%08x, expected 0x%08x\n",
                input, actual, expected);
        fail_count++;
    }
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    VPrefixRed* dut = new VPrefixRed;

    // Edge cases
    check(dut, 0x00000000);
    check(dut, 0xFFFFFFFF);
    check(dut, 0x00000001);
    check(dut, 0x80000000);
    check(dut, 0x00010000);

    // Single bits: once a 1 is seen, all higher bits should be 1
    for (int i = 0; i < 32; i++)
        check(dut, 1u << i);

    // Multiple patterns
    check(dut, 0x55555555);
    check(dut, 0xAAAAAAAA);
    check(dut, 0x0F0F0F0F);
    check(dut, 0xF0F0F0F0);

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
