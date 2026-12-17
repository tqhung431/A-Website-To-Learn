# Zephyr for the Module 9 labs: Zephyr v4.5.0 on the same QEMU mps2-an385 board, built
# with the same arm-none-eabi-gcc (ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb, no Zephyr SDK).
# A lab Makefile sets NAME, then includes this file. The lab directory is a Zephyr
# application (CMakeLists.txt, prj.conf, src/); solution/ is another, complete one.
#
#   make            build YOUR application and check its output under QEMU
#   make SOL=1      the same with the reference solution
#   make run        just run it (Ctrl-A X quits QEMU)
#   make clean
#
# Zephyr needs Python 3 with a few packages (see labs/rtos/README.md); set PYTHON if
# they live in a virtual environment that is not active.

ZEPHYR_TAG  ?= v4.5.0
ZEPHYR_DIR  ?= ../third_party/zephyr
CMSIS6_DIR  ?= ../third_party/zephyr-modules/cmsis_6
CMSIS6_REV  := 1c1840af7a7e757d6e2fec3ddb0e5ce0dfcc93c8 # the revision zephyr/west.yml pins
BOARD       := mps2/an385
CROSS       ?= arm-none-eabi-
PYTHON      ?= python3
QEMU        ?= qemu-system-arm
COMMON      := ../common

APP   := $(if $(SOL),solution,.)
TAG   := $(if $(SOL),-sol,)
BUILD := build/$(NAME)$(TAG)
ELF   := $(BUILD)/zephyr/zephyr.elf
GNUARMEMB := $(abspath $(dir $(shell which $(CROSS)gcc))..)

QEMU_ARGS := -M mps2-an385 -nographic -monitor none -serial stdio \
             -semihosting-config enable=on,target=native -icount shift=4,sleep=off
TIMEOUT ?= 20

.DEFAULT_GOAL := test
.PHONY: test run clean $(ELF)
test: $(ELF)
	@$(COMMON)/check.sh "$(QEMU) $(QEMU_ARGS) -kernel $(ELF)" tests/expected.txt $(TIMEOUT)

run: $(ELF)
	$(QEMU) $(QEMU_ARGS) -kernel $(ELF)

# Always ask ninja: it knows when prj.conf, an overlay or a source file changed.
$(ELF): | $(ZEPHYR_DIR)/.git $(CMSIS6_DIR)/.git
	@mkdir -p build; if [ ! -f $(BUILD)/build.ninja ]; then \
		ZEPHYR_BASE=$(abspath $(ZEPHYR_DIR)) ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb \
		GNUARMEMB_TOOLCHAIN_PATH=$(GNUARMEMB) \
		cmake -S $(APP) -B $(BUILD) -GNinja -DBOARD=$(BOARD) \
			-DZEPHYR_MODULES="$(abspath $(CMSIS6_DIR));$(abspath $(COMMON)/zephyr)" \
			-DPython3_EXECUTABLE=$(shell which $(PYTHON)) \
			-DLAB_COMMON=$(abspath $(COMMON)/zephyr) \
			-DEXTRA_CFLAGS="-include $(abspath $(COMMON)/zephyr/gcc13_compat.h)" \
			> $(BUILD).cmake.log 2>&1 \
		|| { cat $(BUILD).cmake.log; rm -rf $(BUILD); exit 1; }; \
	fi
	@ninja -C $(BUILD) > $(BUILD).ninja.log 2>&1 || { cat $(BUILD).ninja.log; exit 1; }
	@grep -i "warning:" $(BUILD).ninja.log || true

$(ZEPHYR_DIR)/.git:
	git -c advice.detachedHead=false clone --quiet --depth 1 --branch $(ZEPHYR_TAG) \
		https://github.com/zephyrproject-rtos/zephyr.git $(ZEPHYR_DIR)

$(CMSIS6_DIR)/.git:
	git init --quiet $(CMSIS6_DIR)
	git -C $(CMSIS6_DIR) fetch --quiet --depth 1 \
		https://github.com/zephyrproject-rtos/CMSIS_6.git $(CMSIS6_REV)
	git -C $(CMSIS6_DIR) -c advice.detachedHead=false checkout --quiet FETCH_HEAD

clean:
	rm -rf build
