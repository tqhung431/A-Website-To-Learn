NAME  := bitmap
SRCS  := bitmap.c
include ../common/lab.mk

.PHONY: stats
# make stats MIB=256 ROUNDS=200000   (-O2, no sanitizers)
MIB    ?= 256
ROUNDS ?= 200000
stats: tools/cmasim.c $(SRC_DIR)/bitmap.c bitmap.h
	@mkdir -p build
	$(CC) $(CSTD) -O2 -Wall -Wextra -Werror $(CPPFLAGS) -o build/cmasim$(TAG) tools/cmasim.c $(SRC_DIR)/bitmap.c
	./build/cmasim$(TAG) $(MIB) $(ROUNDS)
