NAME  := knapsack
SRCS  := knapsack.c
include ../common/lab.mk

.PHONY: run
# make run BUDGET=1024
BUDGET ?= 1024
FILE   ?= samples/features.txt
run: tools/flashfit.c $(SRC_DIR)/knapsack.c knapsack.h
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o build/flashfit$(TAG) tools/flashfit.c $(SRC_DIR)/knapsack.c
	./build/flashfit$(TAG) $(BUDGET) $(FILE)
