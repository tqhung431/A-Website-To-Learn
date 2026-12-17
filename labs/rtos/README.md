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
| `02-scheduler-trace/` | 1.1 | `traceTASK_SWITCHED_IN` hook, fixed event buffer, binary search: a who-runs-when chart |
| `03-task-states/` | 1.2 | `uxTaskGetSystemState`: a `top`-like task table with states, priorities and stack high-water marks |
| `04-queue-pipeline/` | 2.1 | Producer and consumer over a queue in four setups: priorities, queue length, drop vs. backpressure |
| `05-line-splitter/` | 2.2 | Bytes from a fake UART through a stream buffer, split into lines, passed on through a message buffer |
| `06-priority-inversion/` | 3.1 | High, mid and low tasks: a binary semaphore lets mid delay high without bound, a mutex's priority inheritance does not |
| `07-deadlock/` | 3.2 | Two tellers and an auditor over four mutex-guarded accounts: deadlock report, lock ordering, an all-locks audit |
| `08-isr-latency/` | 4.1 | CMSDK timer interrupt, NVIC priority, `xQueueSendFromISR`: interrupt-to-task latency with and without a yield |
| `09-deferred-irq/` | 4.2 | Bursts of software-triggered IRQs handed to a task four ways; which ones lose events |
| `10-soft-timers/` | 5.1 | One-shot and auto-reload software timers: a debounced button (reset from its ISR), a heartbeat, a watchdog |
| `11-event-groups/` | 5.2 | Event groups: wait for three subsystems with a deadline and report the missing ones; a three-worker barrier |
| `12-heap-pool/` | 6.1 | Fragment heap_4 until 1 KiB fails with 7.6 KiB free; an O(1) fixed-block pool with an in-block free list |
| `13-static-mpu/` | 6.2 | No heap: static idle/timer task memory; an MPU region under the running task's stack turns an overflow into a MemManage fault |
| `14-context-switch/` | 7.1 | No FreeRTOS: build a task's initial frame and write `PendSV_Handler`; three tasks in 1 ms round-robin slices |
| `15-mini-scheduler/` | 7.2 | Per-priority ready lists, a bitmap + CLZ, time slicing, a sorted delay list; the tick counter wraps mid-run |
| `16-response-time/` | 8.1 | Utilization, the Liu & Layland bound and RTA for four task sets, then each set run on FreeRTOS and measured |
| `17-tickless/` | 8.2 | `configUSE_TICKLESS_IDLE 2`: sleep on TIMER1, step the tick count, survive early wake-ups; the dual timer as a reference clock |
| `18-zephyr-threads/` | 9.1 | Zephyr: producer and consumer over `k_msgq`, `K_TIMEOUT_ABS_MS` periods, the tick rate set in `prj.conf` |
| `19-zephyr-devicetree/` | 9.2 | Zephyr: an `app.overlay` (`/zephyr,user`, clocks, a disabled node), the CMSDK timer through the counter API, a Kconfig option with a range |

## Requirements

On Ubuntu/Debian:

```bash
sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi qemu-system-arm make git
```

The FreeRTOS labs clone [FreeRTOS-Kernel](https://github.com/FreeRTOS/FreeRTOS-Kernel) tag
`V11.1.0` into `third_party/` on the first build (ignored by git). To use a copy you already
have, pass `FREERTOS_DIR=/path/to/FreeRTOS-Kernel`.

### Zephyr labs (18, 19)

Labs 18 and 19 are Zephyr applications for the `mps2/an385` board. They need a few more tools:

```bash
sudo apt install cmake ninja-build device-tree-compiler python3-venv
python3 -m venv ~/zephyr-venv
~/zephyr-venv/bin/pip install pyelftools PyYAML pykwalify jsonschema packaging anytree tabulate
export PYTHON=~/zephyr-venv/bin/python3
```

The first build clones Zephyr tag `v4.5.0` into `third_party/zephyr` and the `cmsis_6` module
into `third_party/zephyr-modules/` (both ignored by git); no `west` workspace is needed. Pass
`ZEPHYR_DIR=/path/to/zephyr` to use a copy you already have. `make`, `make SOL=1`, `make run`
and `make clean` work as for the other labs.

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
- `common/freertos.mk`, `common/freertos/` — FreeRTOS kernel sources (ARM_CM3 port, `heap_4`;
  a lab picks another with `FREERTOS_HEAP := heap_1` … `heap_5`, or `none` for a static-only build),
  the shared `FreeRTOSConfig.h` and the assert, malloc-failed and stack-overflow hooks.
  `FreeRTOSConfig.h` includes a lab's own `lab_config.h` when there is one (Lab 1.1 uses it for
  its trace hook). `work.c` provides `work_ms()`, a busy loop calibrated against SysTick that
  burns a given number of milliseconds of the calling task's CPU time.

- `common/zephyr.mk` — build and test rules for the Zephyr labs: CMake + Ninja, the same
  QEMU options and output check.
- `common/zephyr/` — `lab.h` (semihosting exit, dual-timer wall clock), a GCC 13 shim for
  `__rbit`, and a small Zephyr module (`elab`) whose idle hook polls the NVIC instead of `WFI`,
  because `WFI` under `-icount` can miss timer expiries.

`boot.c` names the handler of external interrupt *n* `IRQn_Handler` (weak, so a lab can define it);
`mps2.h` gives the ones the labs use readable names, such as `TIMER0_IRQHandler`.

`Reset_Handler` fills `.data` and `.bss` with `0xdeadbeef` before calling the start-up code,
because QEMU's RAM starts zeroed and would hide a missing `.bss` clear.

## Checking every solution

```bash
for d in [0-9][0-9]-*/; do (cd "$d" && make -s SOL=1); done
```
