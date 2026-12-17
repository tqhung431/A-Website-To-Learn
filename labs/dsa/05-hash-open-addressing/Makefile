NAME  := hmap
SRCS  := hmap.c
GIVEN := hmap_common.c
include ../common/lab.mk

.PHONY: stats
# Probe statistics: optimised build, no sanitizers.
stats: stats.c $(GIVEN) $(SRC_DIR)/hmap.c hmap.h
	@mkdir -p build
	$(CC) $(CSTD) -O2 $(CPPFLAGS) -o build/stats$(TAG) stats.c $(GIVEN) $(SRC_DIR)/hmap.c
	./build/stats$(TAG)
