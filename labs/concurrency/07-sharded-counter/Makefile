NAME := counter
SRCS := counter.c
include ../common/lab.mk

# make bench: one shared atomic vs shards packed into one cache line vs padded shards.
# -O2, no sanitizer. The numbers depend on the machine; the ORDER is the lesson.
.PHONY: bench
bench:
	@mkdir -p build
	$(CC) $(CSTD) -O2 -Wall -o build/bench bench.c -pthread
	./build/bench
