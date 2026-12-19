# Shared rules for the C++ version of a DSA lab (the lab's cpp/ folder). Same idea as
# lab.mk: a cpp/Makefile sets NAME and SRCS (files the learner edits, also present in
# solution/), optionally GIVEN, then includes this file.
#
#   make            build and run the tests against YOUR code
#   make SOL=1      the same tests against the reference solution
#   make clean
#
# From the lab folder (one level up), `make cpp` and `make cpp SOL=1` do the same.
# Headers are looked up in solution/ first when SOL=1, so a lab whose code lives in a
# header (templates) ships a starter and a solution header with the same name. A GIVEN
# header that includes such a learner header must use #include <...>: a quoted include
# would find the starter next to it first, even with SOL=1.

CXX      ?= c++
CXXSTD   ?= -std=c++17
CXXFLAGS ?= -Wall -Wextra -Wpedantic -Werror -O1 -g -fno-omit-frame-pointer
SAN      ?= -fsanitize=address,undefined -fno-sanitize-recover=all
LDLIBS   ?=

SRC_DIR := $(if $(SOL),solution,.)
TAG     := $(if $(SOL),-sol,)
BIN     := build/test_$(NAME)$(TAG)
COMMON  := ../../common
DEPS    := $(wildcard *.hpp solution/*.hpp $(COMMON)/*.h)
CPPFLAGS += $(if $(SOL),-Isolution,) -I. -I$(COMMON)

.PHONY: test clean
test: $(BIN)
	./$(BIN)

$(BIN): tests/test_$(NAME).cpp $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CXX) $(CXXSTD) $(CXXFLAGS) $(SAN) $(CPPFLAGS) -o $@ tests/test_$(NAME).cpp $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN) $(LDLIBS)

clean:
	rm -rf build
