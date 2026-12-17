#!/bin/sh
# check.sh "QEMU COMMAND" EXPECTED_FILE TIMEOUT_SECONDS
# Runs the firmware under QEMU, then compares its UART output with the expected text.
cmd=$1 expected=$2 limit=$3
out=build/output.txt

timeout "$limit" $cmd > "$out" 2> build/qemu-stderr.txt
rc=$?
tr -d '\r' < "$out" > "$out.tmp" && mv "$out.tmp" "$out"

if [ "$rc" -eq 124 ]; then
	echo "FAIL: no exit after ${limit}s (stuck in a loop, or interrupts never fire?)"
elif [ "$rc" -ne 0 ]; then
	echo "FAIL: firmware exited with code $rc"
fi
if diff -u "$expected" "$out" > build/output.diff; then
	[ "$rc" -eq 0 ] && { echo "PASS: output matches $expected"; exit 0; }
else
	echo "FAIL: output differs from $expected (- expected, + got):"
	sed 1,2d build/output.diff
fi
[ -s build/qemu-stderr.txt ] && { echo "QEMU said:"; cat build/qemu-stderr.txt; }
exit 1
