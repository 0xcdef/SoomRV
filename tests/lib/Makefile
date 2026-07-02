VERILATOR ?= verilator
VERILATOR_FLAGS = --cc --build --exe -Wall -Wno-UNUSED -Wno-DECLFILENAME -Wno-BLKSEQ \
	-Wno-GENUNNAMED -Wno-ENUMVALUE --assert -sv \
	-CFLAGS "-std=c++14 -Wall -g" \
	-MAKEFLAGS -j$(shell nproc)

SRC_DIR = ../../src/lib

TESTS = test_PopCnt test_PrefixSum test_PrefixRed test_OHEncoder test_PriorityEncoder test_RangeMaskGen test_FIFO

.PHONY: all clean run $(TESTS)

all: $(TESTS)

run: all
	@echo "=== Running Unit Tests ==="
	@PASS=0; FAIL=0; \
	for t in $(TESTS); do \
		echo -n "Running $$t... "; \
		if ./obj_$$t/V* 2>&1; then \
			PASS=$$((PASS+1)); \
		else \
			FAIL=$$((FAIL+1)); \
		fi; \
	done; \
	echo "=== Results: $$PASS passed, $$FAIL failed ===";\
	[ $$FAIL -eq 0 ]

test_PopCnt: tb_PopCnt.cpp $(SRC_DIR)/PopCnt.sv
	$(VERILATOR) $(VERILATOR_FLAGS) --Mdir obj_$@ --top-module PopCnt $(SRC_DIR)/PopCnt.sv tb_PopCnt.cpp

test_PrefixSum: tb_PrefixSum.cpp $(SRC_DIR)/PrefixSum.sv
	$(VERILATOR) $(VERILATOR_FLAGS) --Mdir obj_$@ --top-module PrefixSum $(SRC_DIR)/PrefixSum.sv tb_PrefixSum.cpp

test_PrefixRed: tb_PrefixRed.cpp $(SRC_DIR)/PrefixRed.sv
	$(VERILATOR) $(VERILATOR_FLAGS) --Mdir obj_$@ --top-module PrefixRed $(SRC_DIR)/PrefixRed.sv tb_PrefixRed.cpp

test_OHEncoder: tb_OHEncoder.cpp $(SRC_DIR)/OHEncoder.sv
	$(VERILATOR) $(VERILATOR_FLAGS) --Mdir obj_$@ --top-module OHEncoder $(SRC_DIR)/OHEncoder.sv tb_OHEncoder.cpp

test_PriorityEncoder: tb_PriorityEncoder.cpp $(SRC_DIR)/PriorityEncoder.sv
	$(VERILATOR) $(VERILATOR_FLAGS) --Mdir obj_$@ --top-module PriorityEncoder $(SRC_DIR)/PriorityEncoder.sv tb_PriorityEncoder.cpp

test_RangeMaskGen: tb_RangeMaskGen.cpp $(SRC_DIR)/RangeMaskGen.sv
	$(VERILATOR) $(VERILATOR_FLAGS) --Mdir obj_$@ --top-module RangeMaskGen $(SRC_DIR)/RangeMaskGen.sv tb_RangeMaskGen.cpp

test_FIFO: tb_FIFO.cpp $(SRC_DIR)/FIFO.sv
	$(VERILATOR) $(VERILATOR_FLAGS) --Mdir obj_$@ --top-module FIFO $(SRC_DIR)/FIFO.sv tb_FIFO.cpp

clean:
	rm -rf obj_*
