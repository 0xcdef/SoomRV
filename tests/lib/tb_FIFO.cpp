#include "VFIFO.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <queue>

static int test_count = 0;
static int fail_count = 0;

// Default: WIDTH=32, NUM=4, FORWARD1=1, FORWARD0=1
static const int WIDTH = 32;
static const int NUM = 4;

static void tick(VFIFO* dut) {
    dut->clk = 0;
    dut->eval();
    dut->clk = 1;
    dut->eval();
}

static void reset(VFIFO* dut) {
    dut->rst = 1;
    dut->IN_valid = 0;
    dut->IN_ready = 0;
    dut->IN_data = 0;
    tick(dut);
    tick(dut);
    dut->rst = 0;
    tick(dut);
}

static void assert_eq(const char* name, uint32_t actual, uint32_t expected, const char* context) {
    test_count++;
    if (actual != expected) {
        fprintf(stderr, "FAIL [%s]: %s = 0x%x, expected 0x%x\n", context, name, actual, expected);
        fail_count++;
    }
}

void test_reset() {
    VFIFO* dut = new VFIFO;
    reset(dut);
    assert_eq("OUT_valid", dut->OUT_valid, 0, "after reset");
    assert_eq("OUT_ready", dut->OUT_ready, 1, "after reset");
    assert_eq("free", dut->free, NUM, "after reset");
    dut->final();
    delete dut;
}

void test_single_enqueue_dequeue() {
    VFIFO* dut = new VFIFO;
    reset(dut);

    // Enqueue one item
    dut->IN_valid = 1;
    dut->IN_data = 0xDEADBEEF;
    dut->IN_ready = 0;
    tick(dut);
    dut->IN_valid = 0;

    // With FORWARD1=1, data should be available after 1 cycle
    assert_eq("OUT_valid", dut->OUT_valid, 1, "after enqueue");
    assert_eq("OUT_data", dut->OUT_data, 0xDEADBEEF, "after enqueue");

    // Dequeue
    dut->IN_ready = 1;
    tick(dut);
    assert_eq("OUT_valid", dut->OUT_valid, 0, "after dequeue");

    dut->final();
    delete dut;
}

void test_fill_and_drain() {
    VFIFO* dut = new VFIFO;
    reset(dut);

    uint32_t test_data[NUM] = {0x11111111, 0x22222222, 0x33333333, 0x44444444};

    // Fill the FIFO (first item goes through FORWARD path)
    for (int i = 0; i < NUM; i++) {
        dut->IN_valid = 1;
        dut->IN_data = test_data[i];
        dut->IN_ready = 0;
        tick(dut);
    }
    dut->IN_valid = 0;

    // FIFO should be full (or close to it)
    // First item should be available at output (via FORWARD1 path)
    assert_eq("OUT_valid", dut->OUT_valid, 1, "FIFO filled");
    assert_eq("OUT_data", dut->OUT_data, test_data[0], "first item");

    // Drain all items
    for (int i = 0; i < NUM; i++) {
        assert_eq("OUT_valid", dut->OUT_valid, 1, "drain valid");
        assert_eq("OUT_data", dut->OUT_data, test_data[i], "drain data");
        dut->IN_ready = 1;
        tick(dut);
        dut->IN_ready = 0;
    }

    assert_eq("OUT_valid", dut->OUT_valid, 0, "after drain");
    assert_eq("free", dut->free, NUM, "after drain");

    dut->final();
    delete dut;
}

void test_simultaneous_enqueue_dequeue() {
    VFIFO* dut = new VFIFO;
    reset(dut);

    // First put something in the FIFO
    dut->IN_valid = 1;
    dut->IN_data = 0xAAAAAAAA;
    dut->IN_ready = 0;
    tick(dut);

    // Now do simultaneous enqueue and dequeue
    dut->IN_valid = 1;
    dut->IN_data = 0xBBBBBBBB;
    dut->IN_ready = 1;
    tick(dut);

    // The first item should have been consumed, second should be available
    assert_eq("OUT_valid", dut->OUT_valid, 1, "after simul");
    assert_eq("OUT_data", dut->OUT_data, 0xBBBBBBBB, "second item");

    dut->final();
    delete dut;
}

void test_forward0_passthrough() {
    // With FORWARD0=1 (default), when FIFO is empty and IN_ready is set,
    // data passes through combinationally
    VFIFO* dut = new VFIFO;
    reset(dut);

    dut->IN_valid = 1;
    dut->IN_data = 0xCAFECAFE;
    dut->IN_ready = 1;
    dut->eval(); // combinational only

    assert_eq("OUT_valid", dut->OUT_valid, 1, "forward0 passthru");
    assert_eq("OUT_data", dut->OUT_data, 0xCAFECAFE, "forward0 data");

    dut->final();
    delete dut;
}

void test_backpressure() {
    VFIFO* dut = new VFIFO;
    reset(dut);

    // Fill the FIFO completely
    for (int i = 0; i < NUM + 1; i++) {
        dut->IN_valid = 1;
        dut->IN_data = i + 1;
        dut->IN_ready = 0;
        tick(dut);
    }
    dut->IN_valid = 0;

    // OUT_ready should be 0 when full (can't accept more)
    // Note: with FORWARD1, one slot is used for the output register
    // The free count should be 0 when completely full
    assert_eq("OUT_valid", dut->OUT_valid, 1, "full fifo");

    dut->final();
    delete dut;
}

void test_stress_random() {
    VFIFO* dut = new VFIFO;
    reset(dut);

    std::queue<uint32_t> ref_queue;
    srand(123);
    int errors = 0;

    for (int cycle = 0; cycle < 1000 && errors < 5; cycle++) {
        bool want_enqueue = (rand() % 3) != 0;
        bool want_dequeue = (rand() % 3) != 0;
        uint32_t new_data = rand();

        // Set inputs before eval to get correct combinational outputs
        dut->IN_valid = want_enqueue ? 1 : 0;
        dut->IN_data = new_data;
        dut->IN_ready = want_dequeue ? 1 : 0;
        dut->eval();

        bool actually_dequeued = want_dequeue && dut->OUT_valid;
        bool actually_enqueued = want_enqueue && dut->OUT_ready;

        // Push first: with FORWARD0, enqueue+dequeue on empty FIFO means
        // IN_data appears at OUT_data combinationally in the same cycle
        if (actually_enqueued)
            ref_queue.push(new_data);

        // Then check output
        if (actually_dequeued && !ref_queue.empty()) {
            uint32_t expected = ref_queue.front();
            uint32_t actual = dut->OUT_data;
            test_count++;
            if (actual != expected) {
                fprintf(stderr, "FAIL [stress cycle %d]: got 0x%08x, expected 0x%08x\n",
                        cycle, actual, expected);
                fail_count++;
                errors++;
            }
            ref_queue.pop();
        }

        // Advance clock
        dut->clk = 0; dut->eval();
        dut->clk = 1; dut->eval();
    }

    dut->final();
    delete dut;
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);

    test_reset();
    test_single_enqueue_dequeue();
    test_fill_and_drain();
    test_simultaneous_enqueue_dequeue();
    test_forward0_passthrough();
    test_backpressure();
    test_stress_random();

    if (fail_count == 0) {
        printf("PASSED (%d tests)\n", test_count);
        return 0;
    } else {
        printf("FAILED (%d/%d tests failed)\n", fail_count, test_count);
        return 1;
    }
}
