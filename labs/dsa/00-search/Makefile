NAME := search
SRCS := search.c
include ../common/lab.mk

.PHONY: bench demo-asan demo-plain
# Timing must be measured on an optimised build without sanitizers.
bench: $(SRC_DIR)/search.c bench.c search.h
	@mkdir -p build
	$(CC) $(CSTD) -O2 $(CPPFLAGS) -o build/bench$(TAG) bench.c $(SRC_DIR)/search.c
	./build/bench$(TAG)

# The same buggy program, without and with AddressSanitizer.
demo-plain: demo/off_by_one.c
	@mkdir -p build
	$(CC) $(CSTD) -O0 -g -o build/off_by_one demo/off_by_one.c
	./build/off_by_one

demo-asan: demo/off_by_one.c
	@mkdir -p build
	$(CC) $(CSTD) -O0 -g $(SAN) -o build/off_by_one_asan demo/off_by_one.c
	./build/off_by_one_asan

.PHONY: demo-cache
demo-cache: demo/cache.c
	@mkdir -p build
	$(CC) $(CSTD) -O2 -o build/cache demo/cache.c
	./build/cache
