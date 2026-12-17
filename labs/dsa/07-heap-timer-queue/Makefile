NAME  := timerq
SRCS  := timerq.c
GIVEN := timerq_common.c
include ../common/lab.mk

.PHONY: bench
# Sorted list vs heap: optimised build, no sanitizers.
bench: bench.c $(GIVEN) $(SRC_DIR)/timerq.c timerq.h
	@mkdir -p build
	$(CC) $(CSTD) -O2 $(CPPFLAGS) -o build/bench$(TAG) bench.c $(GIVEN) $(SRC_DIR)/timerq.c
	./build/bench$(TAG)
