NAME  := sorts
SRCS  := sorts.c
GIVEN := sorts_common.c
include ../common/lab.mk

.PHONY: bench
# Timings: optimised build, no sanitizers.
bench: bench.c $(GIVEN) $(SRC_DIR)/sorts.c sorts.h
	@mkdir -p build
	$(CC) $(CSTD) -O2 $(CPPFLAGS) -o build/bench$(TAG) bench.c $(GIVEN) $(SRC_DIR)/sorts.c
	./build/bench$(TAG)
