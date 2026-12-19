# DSA labs (C11, C++17, Rust and Python)

Starter code, tests and reference solutions for the **DSA** track: data structures and
algorithms for any software engineer, with many examples from the Linux kernel and embedded code.
Every lab comes in four languages: **C** (C11) in the lab folder, **C++** (C++17) in its `cpp/`
subfolder, **Rust** (edition 2021, standard library only) in its `rust/` subfolder and **Python**
(3.11 or later, standard library only) in its `python/` subfolder, with the same algorithm and the
same tests.
The lessons themselves are on the website (in Vietnamese):
<https://tqhung431.github.io/A-Website-To-Learn/dsa/>

| Folder | Lab | Topic |
| --- | --- | --- |
| `00-search/` | 0.1 | Test harness, sanitizers, measuring O(n) vs O(log n) |
| `01-dynamic-array/` | 1.1 | Growable array: amortised O(1) push, overflow-safe `realloc` |
| `02-intrusive-list/` | 1.2 | Linux-style `list_head` and `container_of` |
| `03-stack-dts-check/` | 2.1 | Fixed-size stack: bracket checker for device tree sources |
| `04-ring-buffer/` | 2.2 | Lock-free single-producer/single-consumer ring buffer |
| `05-hash-open-addressing/` | 3.1 | Fixed-capacity hash map: linear probing, tombstones, probe statistics |
| `06-hash-kconfig-merge/` | 3.2 | Kernel-style `hlist`, FNV-1a symbol table, `.config` fragment merging |
| `07-heap-timer-queue/` | 4.1 | Min-heap timer queue: O(log n) cancel, stable ties, wrap-safe ticks |
| `08-bst-memory-map/` | 4.2 | Intrusive BST with parent pointers (rbtree shape), address-range overlap checks |
| `09-graph-task-order/` | 5.1 | CSR graph, Kahn's topological sort, three-colour DFS cycle finding |
| `10-graph-mesh-routes/` | 5.2 | BFS hop routes with a fixed-size queue, union-find connectivity |
| `11-sort-algorithms/` | 6.1 | Generic insertion, bottom-up merge and heap sort; stability and comparison counts |
| `12-search-addr2sym/` | 6.2 | Overflow-safe binary search, kallsyms-style address to symbol lookup |
| `13-dp-flash-budget/` | 7.1 | 0/1 knapsack with one dp row and a bit table to rebuild the choice |
| `14-dp-diff-typos/` | 7.2 | Two-row edit distance, LCS line diff, Kconfig symbol suggestions |
| `15-bits-register/` | 8.1 | GENMASK, FIELD_GET/FIELD_PREP, popcount/ffs/fls, bswap, BCM2711 GPIO function select |
| `16-bits-bitmap-alloc/` | 8.2 | Word-at-a-time bitmap search, aligned zero areas, first-fit allocator |

## Requirements

GCC and G++ 11 or newer (or Clang with its sanitizer runtime), GNU Make, a Linux host. On Ubuntu/Debian:

```bash
sudo apt install build-essential
```

## Workflow

Each lab has the same layout:

```
NN-name/
├── name.h / name.c     # starter code: fill in the TODOs
├── tests/test_name.c   # the tests your code must pass
├── solution/           # reference solution (try first, then compare)
├── *_common.c, ...     # given code shared by starter and solution (some labs; do not edit)
├── Makefile
├── cpp/                # the same lab in C++17
    ├── *.hpp / *.cpp   # starter code (the files with TODOs) and given code
    ├── tests/test_name.cpp
    ├── solution/
    └── Makefile
├── rust/               # the same lab in Rust (a crate in the labs/dsa Cargo workspace)
    ├── Cargo.toml
    ├── src/lib.rs      # given code; picks src/x.rs or solution/x.rs (feature "sol")
    ├── src/*.rs        # starter code: the functions with todo!()
    ├── tests/test_name.rs
    └── solution/
└── python/             # the same lab in Python (unittest, nothing to install)
    ├── *.py            # starter code (raise NotImplementedError) and given modules
    ├── tests/test_name.py
    └── solution/       # only the files you edit; given modules are shared
```

```bash
cd labs/dsa/01-dynamic-array
make            # build with -Wall -Wextra -Werror + ASan/UBSan, run the tests on YOUR code
make SOL=1      # the same tests against the reference solution
make cpp        # the C++ version: build cpp/ with -std=c++17 -Wpedantic and the same flags, run its tests
make cpp SOL=1  # the C++ tests against cpp/solution/
make rust       # the Rust version: cargo test in rust/ (debug build, overflow checks on)
make rust SOL=1 # the Rust tests against rust/solution/ (cargo test --features sol)
make python     # the Python version: python3 -m unittest in python/
make python SOL=1 # the Python tests against python/solution/
make clean      # cleans the C and C++ builds (Rust: `make clean` in labs/dsa runs cargo clean)
```

From `labs/dsa/`, `make` (or `make SOL=1`) runs every C lab and `make cpp` (or `make cpp SOL=1`)
every C++ lab, and `make rust` (or `make rust SOL=1`) every Rust lab in one `cargo test --workspace`.
All Rust labs share one Cargo workspace (`labs/dsa/Cargo.toml`) and one `target/` folder.
`make python` (or `make python SOL=1`) runs every Python lab. To run only some Python tests, use
`python3 -m unittest discover -s tests -k NAME` inside a lab's `python/` folder (your code only).

The C++ labs target **C++17**, which many embedded and older toolchains stop at (GCC 8+, Clang 7+);
`-Wpedantic -Werror` keeps C++20 extensions out. For views of arrays they use `lab::span`
(`common/span.hpp`): the part of C++20's `std::span` the labs need, with the same names, so on a
C++20 compiler `std::span` drops straight in.

The C++ labs use the standard library where a C++ programmer would (`lab::span`, `std::optional`,
`std::vector`, `std::atomic`, exceptions, templates) but still implement the data structure
itself: `Vec<T>` is written by hand, not a wrapper around `std::vector`. The extra targets below
(benchmarks and command-line tools) exist for the C version only, except `make -C cpp tsan` in 2.2.

The Rust labs stay in safe Rust except two small given `unsafe` helpers in the ring buffer (2.2).
Where the C lab is built on pointers into the same objects (the `list_head` in 1.2, the timers in
4.1, the parent-linked tree in 4.2), the Rust version keeps the nodes in an arena (`Vec`) and links
them by index: the same algorithm without fighting the borrow checker. Debug builds keep integer
overflow checks and slice bounds checks, which play the part of UBSan and ASan.

The Python labs keep the data structure hand-written: fixed-size lists stand in for C arrays
(the dynamic array, the stack, the heap, the hash table never call `append` on their storage),
and `sorted()`, `heapq`, `bisect` and `int.bit_count()` are off limits in the code you write.
Python ints have no width, so the labs with 32-bit counters and registers (2.2, 3.1, 3.2, 4.1,
8.1, 8.2) mask with `& 0xffffffff` or `& (2**64 - 1)` by hand, and the tests check for it.
Recursion is avoided where a chain can be deeper than Python's limit of about 1000 (5.1, 5.2).
`make python SOL=1` puts `python/solution/` ahead of `python/` on the import path; this needs
Python 3.11 for `python3 -P`.

Extra targets:

| Lab | Target | What it does |
| --- | --- | --- |
| 0.1 | `make bench` | Times linear vs binary search as n doubles (`-O2`, no sanitizers) |
| 0.1 | `make demo-plain` / `make demo-asan` | The same off-by-one bug, silent vs caught by AddressSanitizer |
| 2.1 | `make run FILES="a.dts b.dtsi"` | Runs the checker as a command-line tool |
| 2.2 | `make tsan` | Runs the two-thread test under ThreadSanitizer |
| 3.1 | `make stats` | Probe counts for identity vs golden-ratio hashing (`-O2`, no sanitizers) |
| 3.2 | `make run FILES="base.config frag.cfg"` | Merges config fragments like `merge_config.sh`, prints bucket statistics |
| 4.1 | `make bench` | Sorted linked list vs binary heap as the number of timers grows (`-O2`, no sanitizers) |
| 4.2 | `make run FILES="a.map b.map"` | Checks address ranges for overlaps and prints the sorted map |
| 5.1 | `make run FILE=samples/loop.tasks` | Prints a task order, or the dependency loop that prevents one |
| 5.2 | `make run FAIL=router-stairs` | Hop counts and routes from the coordinator, optionally after nodes fail |
| 6.1 | `make bench` | The three sorts and `qsort()` on random and nearly sorted data |
| 6.2 | `make run MAP=System.map LOG=oops.txt` | Rewrites raw addresses in a log as `function+offset/size` |
| 7.1 | `make run BUDGET=1024` | Picks features for a flash budget, DP against greedy |
| 7.2 | `make run` | Flags typos in a config fragment and diffs two `.config` files |
| 8.1 | `make run REGS=samples/pl011_lcr_h.regs VAL=0x70` | Decodes a register value field by field |
| 8.2 | `make stats` | Simulates fragmentation of a 256 MiB CMA-like region (`-O2`, no sanitizers) |

Cross-build for arm64 and run under user-mode QEMU (no sanitizers, static link):

```bash
make SOL=1 CC=aarch64-linux-gnu-gcc SAN= LDLIBS="-static -pthread" build/test_ring-sol
qemu-aarch64 build/test_ring-sol
```

## Test harness

`common/check.h` is a ~60-line header: `TEST(name)`, `CHECK(cond)`, `CHECK_EQ(a, b)`,
`RUN(name)` and `check_summary()`. A failing check prints `file:line`, the expression and,
for `CHECK_EQ`, both values; the run continues so every failure is visible at once. In C++ it
adds `CHECK_THROWS(expr, type)`, and an exception that escapes a test counts as a failed check
instead of ending the run.
