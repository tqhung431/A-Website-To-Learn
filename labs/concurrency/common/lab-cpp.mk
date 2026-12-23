# Shared rules for the C++ version of a concurrency lab (the lab's cpp/ folder). Same
# targets as lab.mk: make (ThreadSanitizer), make SOL=1, make asan, make race, make clean.
# A cpp/Makefile sets NAME and SRCS (may be empty when the code lives in a header), then
# includes this file. Headers are looked up in solution/ first when SOL=1.

CXX      ?= c++
CXXSTD   ?= -std=c++17
CXXFLAGS ?= -Wall -Wextra -Wpedantic -Werror -O1 -g -fno-omit-frame-pointer
TSAN     := -fsanitize=thread
ASAN     := -fsanitize=address,undefined -fno-sanitize-recover=all
LDLIBS   += -pthread

SRC_DIR := $(if $(SOL),solution,.)
TAG     := $(if $(SOL),-sol,)
COMMON  := ../../common
DEPS    := $(wildcard *.hpp solution/*.hpp $(COMMON)/*.h $(COMMON)/*.hpp)
CPPFLAGS += $(if $(SOL),-Isolution,) -I. -I$(COMMON)
SRCS_ALL = tests/test_$(NAME).cpp $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN)

export TSAN_OPTIONS ?= halt_on_error=1 second_deadlock_stack=1

.PHONY: test asan race clean
test: build/test_$(NAME)$(TAG)-tsan
	./$<
asan: build/test_$(NAME)$(TAG)-asan
	./$<
race: build/test_$(NAME)$(TAG)-race
	./$<

build/test_$(NAME)$(TAG)-tsan: $(SRCS_ALL) $(DEPS)
	@mkdir -p build
	$(CXX) $(CXXSTD) $(CXXFLAGS) $(TSAN) $(CPPFLAGS) -o $@ $(SRCS_ALL) $(LDLIBS)
build/test_$(NAME)$(TAG)-asan: $(SRCS_ALL) $(DEPS)
	@mkdir -p build
	$(CXX) $(CXXSTD) $(CXXFLAGS) $(ASAN) $(CPPFLAGS) -o $@ $(SRCS_ALL) $(LDLIBS)
build/test_$(NAME)$(TAG)-race: $(SRCS_ALL) $(DEPS)
	@mkdir -p build
	$(CXX) $(CXXSTD) $(filter-out -O1,$(CXXFLAGS)) -O2 $(CPPFLAGS) -o $@ $(SRCS_ALL) $(LDLIBS)

clean:
	rm -rf build
