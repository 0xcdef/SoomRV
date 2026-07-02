import os
import subprocess
import colorama
from colorama import Fore
from colorama import Style
import sys

colorama.init()

test_dir = "riscv-tests/isa"
if len(sys.argv) > 1: test_dir = sys.argv[1]

result = subprocess.run(
    ["find", test_dir, "-type", "f", "!", "-size", "0",
     "-exec", "grep", "-IL", ".", "{}", ";"],
    capture_output=True, text=True, check=True
)
arr = result.stdout.split('\n')

# we're running without a runtime, so no misaligned accesses.
arr.remove(f"{test_dir}/rv32ui-p-ma_data")
arr.remove(f"{test_dir}/rv32ui-v-ma_data")

categories = ["rv32mi", "rv32si", "rv32ui", "rv32um", "rv32uc", "rv32ua", "rv32uzba", "rv32uzbb", "rv32uzbs"]

binary = "./obj_dir/VTop"

any_failed = False

for category in categories:
    tests = [test for test in arr if test.find(category) != -1]
    for test in tests:
        print(f"running {test}:", end='')
        result = subprocess.run(
            [binary, "-t", test],
            capture_output=True, text=True
        ).stdout

        if result.startswith("PASSED"):
            print(f" {Fore.GREEN}passed{Style.RESET_ALL}")
        else:
            print(f" {Fore.RED}failed{Style.RESET_ALL}:")
            proc = subprocess.run(
                [binary, "-x", "0", "-t", test],
                capture_output=True, text=True
            )
            output = (proc.stdout + proc.stderr).splitlines()
            print('\n'.join(output[-32:]))
            print("\n")
            any_failed = True

if any_failed:
    exit(-1)
