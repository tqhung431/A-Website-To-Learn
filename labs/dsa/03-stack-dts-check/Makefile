NAME := dts_check
SRCS := dts_check.c
include ../common/lab.mk

.PHONY: run
# make run FILES="samples/*.dts"   (or point it at a kernel tree: arch/arm64/boot/dts/...)
FILES ?= samples/good.dts samples/bad.dts
run: tools/dtscheck.c $(SRC_DIR)/dts_check.c dts_check.h
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(CPPFLAGS) -o build/dtscheck$(TAG) tools/dtscheck.c $(SRC_DIR)/dts_check.c
	-./build/dtscheck$(TAG) $(FILES)
