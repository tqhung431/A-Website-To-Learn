# Shared rules for every DSA lab. A lab Makefile sets NAME and SRCS (files the
# learner edits, also present in solution/), optionally GIVEN (shared files that
# are never edited), then includes this file.
#
#   make            build and run the tests against YOUR code
#   make SOL=1      build and run the tests against the reference solution
#   make clean
#   make cpp        the C++ version of the lab (cpp/), also with SOL=1
#   make rust       the Rust version of the lab (rust/), also with SOL=1
#   make python     the Python version of the lab (python/), also with SOL=1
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

.PHONY: test clean cpp rust python
test: $(BIN)
	./$(BIN)

$(BIN): tests/test_$(NAME).c $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o $@ tests/test_$(NAME).c $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN) $(LDLIBS)

# The C++ version of the lab lives in cpp/ (make cpp, make cpp SOL=1).
cpp:
	@$(MAKE) --no-print-directory -C cpp test

# The Rust version lives in rust/ (make rust, make rust SOL=1): a package of the Cargo
# workspace in labs/dsa; SOL=1 turns on its "sol" feature, which swaps in solution/.
rust:
	cd rust && cargo test $(if $(SOL),--features sol,)

# The Python version lives in python/ (make python, make python SOL=1): standard unittest,
# nothing to install. SOL=1 puts python/solution/ ahead of python/ on the import path, so
# `import x` picks the reference x.py; given modules exist only in python/. (-P: Python 3.11+;
# it keeps the current folder off the path, which would otherwise come first.)
PYTHON3 ?= python3
python:
	cd python && PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=$(if $(SOL),solution:,). $(PYTHON3) -P -m unittest discover -s tests

clean:
	rm -rf build
	@if [ -d cpp ]; then $(MAKE) --no-print-directory -C cpp clean; fi
