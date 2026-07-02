#include "VPriorityEncoder.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>

static int test_count = 0;
static int fail_count = 0;

// Default: BITS=32, N=1
static const int BITS = 32;

static void check(VPriorityEncoder* dut, uint32_t input, int expected_idx, bool expected_valid) {
    dut->IN_data = input;
    dut->eval();

    int actual_idx = dut->OUT_idx[0];
    bool actual_valid = dut->OUT_idxValid[0];
    test_count++;

    if (actual_valid != expected_valid) {
        fprintf(stderr, "FAIL: PriorityEncoder(0x%08x) valid = %d, expected %d\n",
                input, (int)actual_valid, (int)expected_valid);
        fail_count++;
        return;
    }
    if (expected_valid && actual_idx != expected_idx) {
        fprintf(stderr, "FAIL: PriorityEncoder(0x%08x) idx = %d, expected %d\n",
                input, actual_idx, expected_idx);
        fail_count++;
    }
}

// Find index of first set bit (LSB first)
static int find_first_set(uint32_t x) {
    for (int i = 0; i < 32; i++)
        if ((x >> i) & 1) return i;
    return -1;
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    VPriorityEncoder* dut = new VPriorityEncoder;

    // No bits set - invalid
    check(dut, 0x00000000, 0, false);

    // Single bits
    for (int i = 0; i < BITS; i++) {
        check(dut, 1u << i, i, true);
    }

    // Two bits set - should find lowest
    for (int i = 0; i < BITS - 1; i++) {
        uint32_t val = (1u << i) | (1u << (i + 1));
        check(dut, val, i, true);
    }

    // All bits set - first is bit 0
    check(dut, 0xFFFFFFFF, 0, true);

    // Upper half only
    check(dut, 0xFFFF0000, 16, true);

    // Random patterns
    srand(42);
    for (int i = 0; i < 1000; i++) {
        uint32_t val = ((uint32_t)rand() << 16) | (uint32_t)rand();
        if (val == 0) val = 1; // ensure at least one bit set
        int expected = find_first_set(val);
        check(dut, val, expected, true);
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
