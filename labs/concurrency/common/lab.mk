# Shared rules for every concurrency lab (C version). A lab Makefile sets NAME and SRCS
# (files the learner edits, also present in solution/), optionally GIVEN, then includes this.
#
#   make            build and run the tests against YOUR code, under ThreadSanitizer
#   make SOL=1      the same tests against the reference solution
#   make asan       the tests under AddressSanitizer + UBSan instead (TSan and ASan cannot
#                   be combined in one binary); also with SOL=1
#   make race       no sanitizer, -O2: what the code does on a real machine (also SOL=1)
#   make cpp        the C++ version of the lab (cpp/), with the same targets: make cpp SOL=1
#   make rust       the Rust version of the lab (rust/), also with SOL=1
#   make clean
#
# ThreadSanitizer watches every memory access and reports a data race even when this run
# happened to give the right answer. A report makes the test binary exit with status 66,
# so a race fails the lab just like a wrong result.

CC      ?= cc
CSTD    ?= -std=c11 -D_POSIX_C_SOURCE=200809L
CFLAGS  ?= -Wall -Wextra -Werror -O1 -g -fno-omit-frame-pointer
TSAN    := -fsanitize=thread
ASAN    := -fsanitize=address,undefined -fno-sanitize-recover=all
LDLIBS  += -pthread

SRC_DIR := $(if $(SOL),solution,.)
TAG     := $(if $(SOL),-sol,)
COMMON  := ../common
DEPS    := $(wildcard *.h solution/*.h $(COMMON)/*.h)
CPPFLAGS += $(if $(SOL),-Isolution,) -I. -I$(COMMON)
SRCS_ALL = tests/test_$(NAME).c $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN)

# halt_on_error: stop at the first report, so the output shows one clear race.
# second_deadlock_stack: show where both locks of a lock-order inversion were taken.
export TSAN_OPTIONS ?= halt_on_error=1 second_deadlock_stack=1

.PHONY: test asan race clean cpp rust
test: build/test_$(NAME)$(TAG)-tsan
	./$<
asan: build/test_$(NAME)$(TAG)-asan
	./$<
race: build/test_$(NAME)$(TAG)-race
	./$<

build/test_$(NAME)$(TAG)-tsan: $(SRCS_ALL) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(TSAN) $(CPPFLAGS) -o $@ $(SRCS_ALL) $(LDLIBS)
build/test_$(NAME)$(TAG)-asan: $(SRCS_ALL) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(ASAN) $(CPPFLAGS) -o $@ $(SRCS_ALL) $(LDLIBS)
build/test_$(NAME)$(TAG)-race: $(SRCS_ALL) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(filter-out -O1,$(CFLAGS)) -O2 $(CPPFLAGS) -o $@ $(SRCS_ALL) $(LDLIBS)

# The C++ version lives in cpp/: make cpp, make cpp SOL=1 (and make -C cpp asan / race).
cpp:
	@$(MAKE) --no-print-directory -C cpp test

# The Rust version lives in rust/, a package of the Cargo workspace in labs/concurrency.
# SOL=1 turns on its "sol" feature, which swaps in solution/.
rust:
	cd rust && cargo test $(if $(SOL),--features sol,)

clean:
	rm -rf build
	@if [ -d cpp ]; then $(MAKE) --no-print-directory -C cpp clean; fi
