NAME  := search
SRCS  := search.c
GIVEN := symbols_common.c
include ../common/lab.mk

.PHONY: run
# make run MAP=System.map LOG=oops.txt
MAP ?= samples/System.map
LOG ?= samples/oops.txt
run: tools/addr2sym.c $(SRC_DIR)/search.c $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o build/addr2sym$(TAG) tools/addr2sym.c $(SRC_DIR)/search.c $(GIVEN)
	./build/addr2sym$(TAG) $(MAP) < $(LOG)
