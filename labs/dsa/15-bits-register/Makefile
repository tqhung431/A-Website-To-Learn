NAME  := bits
SRCS  := bits.c
include ../common/lab.mk

.PHONY: run
# make run REGS=samples/pl011_lcr_h.regs VAL=0x70
REGS ?= samples/pl011_lcr_h.regs
VAL  ?= 0x70
run: tools/regdump.c $(SRC_DIR)/bits.c bits.h
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o build/regdump$(TAG) tools/regdump.c $(SRC_DIR)/bits.c
	./build/regdump$(TAG) $(REGS) $(VAL)
