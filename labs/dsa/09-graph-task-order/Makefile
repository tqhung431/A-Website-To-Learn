NAME  := graph
SRCS  := toposort.c
GIVEN := graph_common.c
include ../common/lab.mk

.PHONY: run
# make run FILE=samples/loop.tasks
FILE ?= samples/image.tasks
run: tools/taskorder.c $(SRC_DIR)/toposort.c $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o build/taskorder$(TAG) tools/taskorder.c $(SRC_DIR)/toposort.c $(GIVEN)
	-./build/taskorder$(TAG) $(FILE)
