#include "VOHEncoder.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>

static int test_count = 0;
static int fail_count = 0;

// Default: LEN=32, ALLOW_NULL=0
static const int LEN = 32;

static void check(VOHEncoder* dut, uint32_t oh_input, int expected_idx, bool expected_valid) {
    dut->IN_idxOH = oh_input;
    dut->eval();

    int actual_idx = dut->OUT_idx;
    bool actual_valid = dut->OUT_valid;
    test_count++;

    if (actual_valid != expected_valid) {
        fprintf(stderr, "FAIL: OHEncoder(0x%08x) valid = %d, expected %d\n",
                oh_input, actual_valid, expected_valid);
        fail_count++;
        return;
    }
    if (expected_valid && actual_idx != expected_idx) {
        fprintf(stderr, "FAIL: OHEncoder(0x%08x) idx = %d, expected %d\n",
                oh_input, actual_idx, expected_idx);
        fail_count++;
    }
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    VOHEncoder* dut = new VOHEncoder;

    // Each single-bit one-hot input should decode correctly
    for (int i = 0; i < LEN; i++) {
        check(dut, 1u << i, i, true);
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
