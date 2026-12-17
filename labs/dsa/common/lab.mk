# Shared rules for every DSA lab. A lab Makefile sets NAME and SRCS (files the
# learner edits, also present in solution/), optionally GIVEN (shared files that
# are never edited), then includes this file.
#
#   make            build and run the tests against YOUR code
#   make SOL=1      build and run the tests against the reference solution
#   make clean
#
# Sources and headers are looked up in solution/ first when SOL=1, then in the
# lab folder, so a lab can ship a starter file and a solution with the same name.

CC      ?= cc
CSTD    ?= -std=c11
CFLAGS  ?= -Wall -Wextra -Werror -O1 -g -fno-omit-frame-pointer
SAN     ?= -fsanitize=address,undefined -fno-sanitize-recover=all
LDLIBS  ?=

SRC_DIR := $(if $(SOL),solution,.)
TAG     := $(if $(SOL),-sol,)
BIN     := build/test_$(NAME)$(TAG)
COMMON  := ../common
DEPS    := $(wildcard *.h solution/*.h $(COMMON)/*.h)
CPPFLAGS += $(if $(SOL),-Isolution,) -I. -I$(COMMON)

.PHONY: test clean
test: $(BIN)
	./$(BIN)

$(BIN): tests/test_$(NAME).c $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o $@ tests/test_$(NAME).c $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN) $(LDLIBS)

clean:
	rm -rf build
