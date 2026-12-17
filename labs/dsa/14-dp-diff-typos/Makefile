NAME  := ediff
SRCS  := ediff.c
GIVEN := ediff_common.c
include ../common/lab.mk

.PHONY: run
# make run    (typo check of samples/board.cfg, then a diff of two configs)
run: tools/cfgcheck.c tools/minidiff.c $(SRC_DIR)/ediff.c $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o build/cfgcheck$(TAG) tools/cfgcheck.c $(SRC_DIR)/ediff.c $(GIVEN)
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o build/minidiff$(TAG) tools/minidiff.c $(SRC_DIR)/ediff.c $(GIVEN)
	-./build/cfgcheck$(TAG) samples/known.txt samples/board.cfg
	-./build/minidiff$(TAG) samples/old.config samples/new.config
