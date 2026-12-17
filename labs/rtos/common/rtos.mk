# Shared rules for the RTOS labs (QEMU mps2-an385, Cortex-M3). A lab Makefile sets
# NAME, SRCS (files the learner edits, also present in solution/) and GIVEN (shared
# sources), then includes this file.
#
#   make            build YOUR code and check its output under QEMU
#   make SOL=1      the same with the reference solution
#   make run        just run it (Ctrl-A X quits QEMU)
#   make clean

CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
QEMU    ?= qemu-system-arm
COMMON  := ../common
MPS2    := $(COMMON)/mps2

CFLAGS  ?= -O1 -g -Wall -Wextra -Werror
ARCH    := -mcpu=cortex-m3 -mthumb
LDFLAGS := -T $(MPS2)/mps2.ld -nostartfiles --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections

SRC_DIR := $(if $(SOL),solution,.)
TAG     := $(if $(SOL),-sol,)
ELF     := build/$(NAME)$(TAG).elf
CPPFLAGS += $(if $(SOL),-Isolution,) -I. -I$(MPS2)
GIVEN   += $(MPS2)/boot.c $(MPS2)/print.c
DEPS    := $(wildcard *.h solution/*.h $(MPS2)/*.h) $(MPS2)/mps2.ld

# -icount with sleep=off makes virtual time deterministic and skips idle time,
# so a test that waits three "seconds" finishes in well under one.
QEMU_ARGS := -M mps2-an385 -nographic -monitor none -serial stdio \
             -semihosting-config enable=on,target=native -icount shift=4,sleep=off
TIMEOUT ?= 10

.DEFAULT_GOAL := test
.PHONY: test run clean
test: $(ELF)
	@$(COMMON)/check.sh "$(QEMU) $(QEMU_ARGS) -kernel $(ELF)" tests/expected.txt $(TIMEOUT)

run: $(ELF)
	$(QEMU) $(QEMU_ARGS) -kernel $(ELF)

$(ELF): $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CC) $(ARCH) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -Wl,-Map,$(ELF:.elf=.map) -o $@ \
		$(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN)
	@$(CROSS)size $@

clean:
	rm -rf build
