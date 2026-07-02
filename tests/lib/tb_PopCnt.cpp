#include "VPopCnt.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>

static int test_count = 0;
static int fail_count = 0;

static void check(VPopCnt* dut, uint32_t input, int expected) {
    dut->in = input;
    dut->eval();
    int actual = dut->res;
    test_count++;
    if (actual != expected) {
        fprintf(stderr, "FAIL: PopCnt(0x%08x) = %d, expected %d\n", input, actual, expected);
        fail_count++;
    }
}

static int ref_popcnt(uint32_t x) {
    int count = 0;
    while (x) { count += x & 1; x >>= 1; }
    return count;
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    VPopCnt* dut = new VPopCnt;

    // Edge cases
    check(dut, 0x00000000, 0);
    check(dut, 0xFFFFFFFF, 32);
    check(dut, 0x00000001, 1);
    check(dut, 0x80000000, 1);
    check(dut, 0x55555555, 16);
    check(dut, 0xAAAAAAAA, 16);

    // Powers of two
    for (int i = 0; i < 32; i++)
        check(dut, 1u << i, 1);

    // Masks
    for (int i = 0; i < 32; i++)
        check(dut, (1u << i) - 1, i);

    // Random patterns
    srand(42);
    for (int i = 0; i < 1000; i++) {
        uint32_t val = ((uint32_t)rand() << 16) | (uint32_t)rand();
        check(dut, val, ref_popcnt(val));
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
