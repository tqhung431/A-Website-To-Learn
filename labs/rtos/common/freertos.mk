# FreeRTOS for the RTOS labs: kernel V11.1.0, Cortex-M3 port, heap_4.
# Included by a lab Makefile before ../common/rtos.mk. The kernel is cloned once into
# ../third_party (not committed); set FREERTOS_DIR to use another copy.

FREERTOS_TAG ?= V11.1.0
FREERTOS_DIR ?= ../third_party/FreeRTOS-Kernel
FR := $(FREERTOS_DIR)

# A lab may pick another heap_N, or none (configSUPPORT_DYNAMIC_ALLOCATION 0).
FREERTOS_HEAP ?= heap_4
HEAP_SRC := $(if $(filter none,$(FREERTOS_HEAP)),,$(FR)/portable/MemMang/$(FREERTOS_HEAP).c)

GIVEN += $(FR)/tasks.c $(FR)/queue.c $(FR)/list.c $(FR)/timers.c $(FR)/event_groups.c $(FR)/stream_buffer.c \
         $(FR)/portable/GCC/ARM_CM3/port.c $(HEAP_SRC) \
         ../common/freertos/hooks.c ../common/freertos/work.c ../common/mps2/startup.c ../common/mps2/uart.c
CPPFLAGS += -I../common/freertos -I$(FR)/include -I$(FR)/portable/GCC/ARM_CM3

# Every kernel source waits for the clone (also under make -j).
$(filter $(FR)/%,$(GIVEN)): | $(FR)/.git
$(FR)/.git:
	git -c advice.detachedHead=false clone --quiet --depth 1 --branch $(FREERTOS_TAG) \
		https://github.com/FreeRTOS/FreeRTOS-Kernel.git $(FREERTOS_DIR)
