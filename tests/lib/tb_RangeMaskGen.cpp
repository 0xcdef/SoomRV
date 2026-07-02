#include "VRangeMaskGen.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>

static int test_count = 0;
static int fail_count = 0;

// Default: LENGTH=16, OUTPUT_ON_EQUAL=0, START_SHIFT=0, END_SHIFT=0
static const int LENGTH = 16;

static void check(VRangeMaskGen* dut, bool allOnes, bool enable,
                  int startIdx, int endIdx, uint16_t expected) {
    dut->IN_allOnes = allOnes;
    dut->IN_enable = enable;
    dut->IN_startIdx = startIdx;
    dut->IN_endIdx = endIdx;
    dut->eval();

    uint16_t actual = dut->OUT_range;
    test_count++;

    if (actual != expected) {
        fprintf(stderr, "FAIL: RangeMaskGen(allOnes=%d, en=%d, start=%d, end=%d) = 0x%04x, expected 0x%04x\n",
                allOnes, enable, startIdx, endIdx, actual, expected);
        fail_count++;
    }
}

// Reference: compute range mask with OUTPUT_ON_EQUAL=0, START_SHIFT=0, END_SHIFT=0
static uint16_t ref_range_mask(bool allOnes, bool enable, int startIdx, int endIdx) {
    uint16_t result = 0;
    bool active = (startIdx > endIdx); // OUTPUT_ON_EQUAL=0

    for (int i = 0; i < LENGTH; i++) {
        bool doEnd = (i == endIdx);
        bool doStart = (i == startIdx);

        if (doStart && doEnd) active = false; // OUTPUT_ON_EQUAL=0
        else if (doStart) active = true;
        else if (doEnd) active = false;

        if ((active && enable) || allOnes)
            result |= (1u << i);
    }
    return result;
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    VRangeMaskGen* dut = new VRangeMaskGen;

    // allOnes should always produce all ones
    check(dut, true, false, 0, 0, 0xFFFF);
    check(dut, true, true, 5, 10, 0xFFFF);

    // disabled should produce all zeros (no allOnes)
    check(dut, false, false, 0, 15, 0x0000);

    // Test all valid start/end combinations
    for (int s = 0; s < LENGTH; s++) {
        for (int e = 0; e < LENGTH; e++) {
            uint16_t expected = ref_range_mask(false, true, s, e);
            check(dut, false, true, s, e, expected);
        }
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
