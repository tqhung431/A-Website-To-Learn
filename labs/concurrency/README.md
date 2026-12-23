# Concurrency labs (C11, C++17 and Rust)

Starter code, tests and reference solutions for the **Concurrency** track: threads, locks,
condition variables, atomics and lock-free code, for any software engineer (servers, desktop
apps, embedded Linux, firmware with an RTOS). Every lab comes in three languages: **C** (C11 with
POSIX threads) in the lab folder, **C++** (C++17, `std::thread`) in its `cpp/` subfolder and
**Rust** (edition 2021, standard library only) in its `rust/` subfolder, with the same tests.
The lessons themselves are on the website (in Vietnamese):
<https://tqhung431.github.io/A-Website-To-Learn/concurrency/>

| Folder | Lab | Topic |
| --- | --- | --- |
| `00-histogram/` | 0.1 | Split work across threads; see a data race lose counts; fix it with per-thread results |
| `01-bank/` | 1.1 | One mutex per account, an invariant across two locks, lock ordering, consistent snapshots |
| `02-blocking-queue/` | 2.1 | Bounded blocking queue: two condition variables, wait in a loop, close that wakes everyone |
| `03-rwlock/` | 3.1 | Writer-preferring reader-writer lock from a mutex and two condition variables; a config table |
| `04-thread-pool/` | 4.1 | Fixed-size thread pool: task queue, `wait` that counts running tasks, tasks that submit tasks, draining shutdown (C++: futures) |
| `05-spin-seqlock/` | 5.1 | Spinlock (test-and-test-and-set) and seqlock on atomics with explicit memory orders |
| `06-lockfree-stack/` | 6.1 | Treiber stack with compare-and-swap and a tagged head; the ABA problem replayed step by step |
| `07-sharded-counter/` | 7.1 | Sharded counter with one cache line per shard; `make bench` measures false sharing |
| `08-cache/` | 8.1 | Capstone: sharded read-through cache with single-flight loads, loads outside the lock, failures not cached |

## Requirements

GCC and G++ 11 or newer, or Clang with its sanitizer runtime (on Ubuntu: `libclang-rt-18-dev`),
GNU Make, a Linux host, and for the Rust labs a stable Rust toolchain (`rustup`). On Ubuntu/Debian:

```bash
sudo apt install build-essential
```

If ThreadSanitizer stops with `unexpected memory mapping` on a recent kernel, lower the address
randomisation for the session: `sudo sysctl -w vm.mmap_rnd_bits=28`.

## Workflow

```
NN-name/
├── name.h / name.c     # starter code: fill in the TODOs
├── tests/test_name.c   # the tests your code must pass
├── solution/           # reference solution (try first, then compare)
├── Makefile
├── cpp/                # the same lab in C++17
└── rust/               # the same lab in Rust (a crate in the labs/concurrency Cargo workspace)
```

```bash
cd labs/concurrency/00-histogram
make            # build with ThreadSanitizer (-fsanitize=thread), run the tests on YOUR code
make SOL=1      # the same tests against the reference solution
make asan       # the same tests with AddressSanitizer + UBSan instead (they cannot be combined)
make race       # -O2, no sanitizer: watch a race give wrong answers at full speed
make bench      # 07-sharded-counter only: one atomic vs packed vs padded shards, -O2
make cpp        # the C++ version (cpp/), also under ThreadSanitizer; make cpp SOL=1 for the solution
make rust       # the Rust version: cargo test in rust/; make rust SOL=1 for the solution
make clean
```

From `labs/concurrency/`, `make`, `make cpp` and `make rust` (each with or without `SOL=1`) run
every lab in that language.

### Why ThreadSanitizer by default

A data race is a bug that most runs do not show. ThreadSanitizer watches every memory access and
lock while the tests run and reports two threads touching the same memory without ordering
between them, with both stacks. A report ends the run with exit code 66, so **a race fails the
lab even if every check passed**. It also reports *lock-order inversion*: two mutexes taken in
opposite orders by different threads, which can deadlock even if this run did not.

### Deadlocks and the watchdog

A deadlock does not crash, it hangs. The C and C++ tests start `watchdog(60)` (`common/watchdog.h`):
if the tests are still running after 60 seconds, it prints the name of the test that hung and ends
the run with exit code 2. The Rust tests wrap the threaded tests in `labtest::deadline(seconds, || ...)`, which fails
the test instead of hanging.

### Rust

Safe Rust refuses to compile a data race: you cannot share `&mut` between threads, and a
`Mutex<T>` owns the data it protects. Most Rust starters therefore begin at `todo!()` rather than
with the racy version (labs 6.1 to 8.1 start from a version that compiles and gives wrong
results), and the tests aim at what the compiler cannot check: deadlocks, lost
wake-ups, wrong results. Debug builds keep integer overflow checks.

## Test harness

`common/check.h` is the same small harness as the DSA labs: `TEST`, `CHECK`, `CHECK_EQ`, `RUN`,
`check_summary()` (and `CHECK_THROWS` in C++). Its counters are not thread-safe, so the tests call
`CHECK` from the main thread only: worker threads return what they saw.
