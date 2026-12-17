# RTOS labs

Firmware, tests and reference solutions for the **RTOS** track. The lessons (in Vietnamese)
are at <https://tqhung431.github.io/A-Website-To-Learn/rtos/>.

Every lab is a Cortex-M3 program for the QEMU `mps2-an385` board. `make` builds it with
`arm-none-eabi-gcc`, runs it under QEMU and compares its UART output with
`tests/expected.txt`. QEMU runs with `-icount shift=4,sleep=off`, so virtual time is
deterministic and idle time is skipped: a lab that waits three seconds finishes in well under one.
The firmware ends the run through Arm semihosting with an exit code.

| Folder | Lab | Topic |
| --- | --- | --- |
| `00-bare-metal/` | 0.1 | No RTOS: `.data`/`.bss` start-up code, CMSDK UART driver, SysTick at 1 kHz |
| `01-first-tasks/` | 0.2 | First FreeRTOS tasks: priorities, preemption, `xTaskDelayUntil` vs `vTaskDelay` |

## Requirements

On Ubuntu/Debian:

```bash
sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi qemu-system-arm make git
```

The FreeRTOS labs clone [FreeRTOS-Kernel](https://github.com/FreeRTOS/FreeRTOS-Kernel) tag
`V11.1.0` into `third_party/` on the first build (ignored by git). To use a copy you already
have, pass `FREERTOS_DIR=/path/to/FreeRTOS-Kernel`.

## Running a lab

```bash
cd 00-bare-metal
make            # your code: build, run under QEMU, compare the output
make SOL=1      # the same with the reference solution
make run        # just run it and show the UART output
make clean
```

## Layout

- `common/rtos.mk` — build and test rules (`NAME`, `SRCS` the learner edits, `GIVEN` shared sources).
- `common/check.sh` — runs QEMU with a timeout and diffs the output.
- `common/mps2/` — linker script, vector table and reset handler, UART, SysTick and semihosting
  helpers for `mps2-an385`. `startup.c` and `uart.c` here are the Lab 0.1 solutions,
  used by the later labs.
- `common/freertos.mk`, `common/freertos/` — FreeRTOS kernel sources (ARM_CM3 port, `heap_4`),
  the shared `FreeRTOSConfig.h` and the assert, malloc-failed and stack-overflow hooks.

`Reset_Handler` fills `.data` and `.bss` with `0xdeadbeef` before calling the start-up code,
because QEMU's RAM starts zeroed and would hide a missing `.bss` clear.

## Checking every solution

```bash
for d in [0-9][0-9]-*/; do (cd "$d" && make -s SOL=1); done
```
