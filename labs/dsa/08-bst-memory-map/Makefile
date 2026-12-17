NAME  := region
SRCS  := bst.c region.c
GIVEN := bst_common.c
include ../common/lab.mk

.PHONY: run
# make run FILES="a.map b.map"
FILES ?= samples/soc.map samples/bad.map
run: tools/memmap.c $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o build/memmap$(TAG) tools/memmap.c $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN)
	-./build/memmap$(TAG) $(FILES)
