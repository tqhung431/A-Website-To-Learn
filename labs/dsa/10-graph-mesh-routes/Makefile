NAME  := routes
SRCS  := routes.c
GIVEN := mesh_common.c
include ../common/lab.mk

.PHONY: run
# make run FAIL=router-stairs
FILE ?= samples/home.mesh
FAIL ?=
run: tools/meshroute.c $(SRC_DIR)/routes.c $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o build/meshroute$(TAG) tools/meshroute.c $(SRC_DIR)/routes.c $(GIVEN)
	-./build/meshroute$(TAG) $(FILE) $(FAIL)
