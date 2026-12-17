NAME := ring
SRCS := ring.c
LDLIBS := -pthread
include ../common/lab.mk

.PHONY: tsan
# ThreadSanitizer cannot be combined with AddressSanitizer: separate build.
tsan: tests/test_ring.c $(SRC_DIR)/ring.c ring.h
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) -fsanitize=thread $(CPPFLAGS) -o build/test_ring_tsan$(TAG) tests/test_ring.c $(SRC_DIR)/ring.c -pthread
	./build/test_ring_tsan$(TAG)
