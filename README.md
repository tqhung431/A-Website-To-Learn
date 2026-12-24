# Lab Tự Học

*Lab Tự Học* means “self-study lab”.

A lab-first website for learning **BSP / embedded Linux with Yocto**, **data structures &
algorithms** (for any software engineer, with many embedded examples), **RTOS on
microcontrollers** (FreeRTOS on Cortex-M), **system design** for web services that stay fast
and available under load, **IT business analysis** for software projects, **AI fundamentals** from regression to LLMs and RAG, **concurrency** in C, C++ and Rust under ThreadSanitizer, **AI agents in development** (using coding agents such as Claude Code effectively and economically), plus two language tracks: **English**, one collocation a day to shadow, and **Chinese** from scratch with role-play speaking practice. The lessons are written in **Vietnamese**; the repository
(folder names, code, comments and docs) is in English.

**Live site:** <https://tqhung431.github.io/A-Website-To-Learn/>

[![Labs](https://github.com/tqhung431/A-Website-To-Learn/actions/workflows/labs.yml/badge.svg)](https://github.com/tqhung431/A-Website-To-Learn/actions/workflows/labs.yml)
[![Deploy](https://github.com/tqhung431/A-Website-To-Learn/actions/workflows/deploy.yml/badge.svg)](https://github.com/tqhung431/A-Website-To-Learn/actions/workflows/deploy.yml)

Every lesson follows the same rhythm: just enough theory, numbered steps with real commands,
a *checkpoint* with the expected output, a troubleshooting table, and self-check questions.
No board is needed to start: the BSP labs run on QEMU (`qemuarm64`), the DSA labs run on any
Linux host, the RTOS labs run on an emulated Cortex-M3 (QEMU `mps2-an385`), and the system design
labs run on one machine with Python 3.11+, the business analysis labs need only a text editor
(plus Python with sqlite3 for the SQL lab), the AI labs need Python 3.11+ with numpy and run on a
laptop CPU in seconds, and the concurrency labs need GCC or Clang with ThreadSanitizer (and `cargo` for Rust)
on any multi-core Linux host. The AI agents labs need only Python 3.11+: scripted fakes stand in
for the model, so they run offline and cost nothing.

## Tracks

### BSP & Firmware (Yocto Scarthgap 5.0 LTS)

| Module | Folder | Topics |
| --- | --- | --- |
| 0 | `bsp/00-getting-started` | What a BSP is; host setup |
| 1 | `bsp/01-foundations` | Boot flow, cross-compiling, device tree basics |
| 2 | `bsp/02-yocto-basics` | Yocto architecture, first image on QEMU, anatomy of a build |
| 3 | `bsp/03-layer-recipe` | Custom layer, first recipe, `.bbappend` |
| 4 | `bsp/04-custom-image` | BitBake syntax, image & packagegroup, systemd service, production image |
| 5 | `bsp/05-kernel` | Kernel in Yocto, config fragments, kernel patches |
| 6 | `bsp/06-device-tree` | Reading a real DTS (Raspberry Pi 4), custom DTB for QEMU |
| 7 | `bsp/07-u-boot` | Building, customising and booting Linux from U-Boot |
| 8 | `bsp/08-bsp-layer` | BSP layer and a custom `MACHINE`; real Raspberry Pi 4 |
| 9 | `bsp/09-driver` | Out-of-tree kernel module, platform driver bound through the device tree |
| 10 | `bsp/10-sdk-devtool-debug` | SDK, `devtool`, gdb / strace / perf |
| 11 | `bsp/11-buildroot` | Buildroot vs Yocto, `BR2_EXTERNAL` |
| 12 | `bsp/12-advanced` | A/B OTA with U-Boot and RAUC, signed FIT images, boot-time optimisation |

### DSA — data structures & algorithms (C11, C++17, Rust and Python)

For any software engineer, not only firmware: each module maps to everyday software (databases,
build tools, `git diff`, event loops) as well as to the kernel and embedded code its labs use.


| Module | Folder | Labs (code in `labs/dsa/`) |
| --- | --- | --- |
| 0 | `dsa/00-getting-started` | 0.1 test harness, sanitizers, binary search, measuring Big-O |
| 1 | `dsa/01-arrays-lists` | 1.1 dynamic array · 1.2 Linux-style `list_head` |
| 2 | `dsa/02-stack-queue` | 2.1 bracket checker for `.dts` files · 2.2 lock-free SPSC ring buffer |
| 3 | `dsa/03-hash-tables` | 3.1 allocation-free open-addressing hash map · 3.2 Kconfig symbol table and config-fragment merge tool |
| 4 | `dsa/04-trees-heaps` | 4.1 binary-heap timer queue · 4.2 BST memory map with overlap detection |
| 5 | `dsa/05-graphs` | 5.1 BitBake-style task ordering (topological sort, cycle reporting) · 5.2 mesh routes with BFS and union-find |
| 6 | `dsa/06-sorting-searching` | 6.1 insertion, merge and heap sort behind a qsort-style API · 6.2 decoding oops addresses with binary search |
| 7 | `dsa/07-dynamic-programming` | 7.1 0/1 knapsack for a flash budget · 7.2 edit distance for Kconfig typos and an LCS line diff |
| 8 | `dsa/08-bit-manipulation` | 8.1 register fields, GENMASK and GPIO function select · 8.2 a CMA-style bitmap allocator |

Every lab comes in C (`make`), C++ (`make cpp`), Rust (`make rust`) and Python (`make python`), with the same tests.
See [`labs/dsa/README.md`](labs/dsa/README.md) for how the DSA labs
are built and tested.

### RTOS — FreeRTOS on Cortex-M

| Module | Folder | Labs (code in `labs/rtos/`) |
| --- | --- | --- |
| 0 | `rtos/00-getting-started` | 0.1 bare-metal start-up code, UART and SysTick · 0.2 first FreeRTOS tasks: priorities and `xTaskDelayUntil` |
| 1 | `rtos/01-tasks-scheduler` | 1.1 scheduler trace: a who-runs-when chart from `traceTASK_SWITCHED_IN` · 1.2 a `top`-like task table: states, priorities, stack high-water marks |
| 2 | `rtos/02-communication` | 2.1 one queue, four setups: depth, drops found by sequence numbers, backpressure · 2.2 a line splitter: stream buffer in, message buffer out |
| 3 | `rtos/03-synchronization` | 3.1 priority inversion: binary semaphore vs. mutex on a scheduler chart · 3.2 deadlock: a wait-for report, lock ordering, a consistent audit |
| 4 | `rtos/04-interrupts` | 4.1 timer interrupt to task latency, with and without `portYIELD_FROM_ISR` · 4.2 deferred processing: binary vs. counting semaphore vs. task notification |
| 5 | `rtos/05-timers-events` | 5.1 software timers: debounce from an ISR, heartbeat, a software watchdog · 5.2 event groups: a boot wait with a deadline, a barrier |
| 6 | `rtos/06-memory` | 6.1 heap_4 fragmentation and a fixed-block pool · 6.2 no heap at all: static allocation and an MPU stack guard |
| 7 | `rtos/07-kernel-internals` | 7.1 a context switch by hand: initial frame and `PendSV_Handler`, no FreeRTOS · 7.2 a priority scheduler: ready bitmap + CLZ, time slicing, a delay list across tick wrap-around |
| 8 | `rtos/08-real-time-analysis` | 8.1 response-time analysis vs. measured response times from the critical instant · 8.2 tickless idle: our own `vPortSuppressTicksAndSleep`, checked against an independent clock |
| 9 | `rtos/09-zephyr` | 9.1 Zephyr threads and a message queue: absolute sleeps, drops, Kconfig · 9.2 a devicetree overlay, a counter driver and our own Kconfig option |

All ten RTOS modules (0–9) are written; the overview is on the
[RTOS overview page](https://tqhung431.github.io/A-Website-To-Learn/rtos/). See
[`labs/rtos/README.md`](labs/rtos/README.md) for how the RTOS labs are built and tested.

### System design — web services under load

| Module | Folder | Labs (code in `labs/system-design/`, Python 3.11+, standard library only) |
| --- | --- | --- |
| 0 | `system-design/00-foundations` | 0.1 a latency histogram: HdrHistogram-style buckets, percentiles in bounded memory, merging · 0.2 a load generator: queue simulation, closed vs. open loop, coordinated omission, Little's law |
| 1 | `system-design/01-load-balancing` | 1.1 round robin, least outstanding, power of two choices and a consistent hash ring, measured with one slow server · 1.2 an asyncio reverse proxy: retries for idempotent methods, timeouts, outlier ejection, health checks, draining |
| 2 | `system-design/02-caching` | 2.1 an O(1) LRU cache with TTL, negative caching and jittered expiry, measured on a Zipf workload · 2.2 cache stampede: single flight, probabilistic early refresh (XFetch), stale-while-revalidate |
| 3 | `system-design/03-resilience` | 3.1 backoff with jitter and a retry budget, measured in a metastable retry-storm simulation · 3.2 a sliding-window circuit breaker with half-open trials and an asyncio bulkhead |
| 4 | `system-design/04-rate-limiting` | 4.1 a sliding window counter, a token bucket with Retry-After and per-client limits in bounded memory · 4.2 load shedding: a CoDel queue and an AIMD concurrency limit, goodput at 80–200 % load |
| 5 | `system-design/05-queues` | 5.1 an SQS-style job queue: visibility timeout, receipts, heartbeats, dead-letter queue · 5.2 idempotency keys on sqlite3, a transactional outbox, a relay and a deduplicating consumer |
| 6 | `system-design/06-data` | 6.1 replicas with lag and a router that keeps read-your-writes and monotonic reads with LSNs · 6.2 fixed partitions with a minimal-move rebalance, against hash mod N, and a hot partition |
| 7 | `system-design/07-consensus` | 7.1 quorum reads and writes, versions and read repair, R/W against nodes down · 7.2 a leader lease with fencing tokens, against a partition, a pause and a slow clock |
| 8 | `system-design/08-operations` | 8.1 an SLO with an error budget and multi-window burn-rate alerts over per-minute running totals, against five incidents |
| 9 | `system-design/09-case-study` | 9.1 a URL shortener on asyncio and sqlite3: base 62, Snowflake ids, an LRU cache with negative caching, per-client rate limits, metrics, end-to-end tests and a load test |

All ten modules are written; the roadmap is on the
[System design overview page](https://tqhung431.github.io/A-Website-To-Learn/system-design/). See
[`labs/system-design/README.md`](labs/system-design/README.md) for the lab workflow.

### Business analysis — IT BA for a software project

One case runs through the track: the learner is the BA in the IT team of a coffee chain, working
with an outsourced Scrum team on a pre-order app. Most labs are written deliverables checked
against a rubric and a model answer; Lab 7.3 is SQL with an automatic check.

| Module | Folder | Labs |
| --- | --- | --- |
| 0 | `business-analysis/00-foundations` | What an IT BA does, the SDLC and the documents · 0.1 a problem statement |
| 1 | `business-analysis/01-stakeholders` | 1.1 a stakeholder map · 1.2 an interview plan |
| 2 | `business-analysis/02-elicitation` | 2.1 interview notes · 2.2 root cause analysis |
| 3 | `business-analysis/03-process` | 3.1 an AS-IS process · 3.2 a TO-BE process |
| 4 | `business-analysis/04-requirements` | 4.1 user stories · 4.2 acceptance criteria · 4.3 a use case and an SRS outline |
| 5 | `business-analysis/05-prioritisation` | 5.1 a story map and MVP cut · 5.2 a sprint backlog with DoR/DoD |
| 6 | `business-analysis/06-data-ui` | 6.1 a data model · 6.2 a wireframe · 6.3 an API spec for a payment gateway |
| 7 | `business-analysis/07-validation` | 7.1 UAT · 7.2 change requests · 7.3 SQL on pilot data (`labs/business-analysis/00-sql-pilot`) |
| 8 | `business-analysis/08-capstone` | 8.1 a BRD · 8.2 a presentation |

### AI fundamentals — from regression to LLMs and RAG

For learners new to AI. Every idea is rebuilt from scratch in Python and numpy on small, seeded
data from the same coffee chain as the BA track; no GPU, no paid API. See
[`labs/ai/README.md`](labs/ai/README.md) for the lab workflow.

| Module | Folder | Labs (`labs/ai/`) |
| --- | --- | --- |
| 0 | `ai/00-foundations` | 0.1 hand-written rules vs naive Bayes (`00-rules-vs-learning`) · 0.2 numpy and k-NN (`01-numpy-basics`) |
| 1 | `ai/01-math` | 1.1 gradient descent and momentum (`02-gradient-descent`) |
| 2 | `ai/02-regression` | 2.1 linear regression (`03-linear-regression`) · 2.2 overfitting and ridge (`04-overfitting`) |
| 3 | `ai/03-classification` | 3.1 logistic regression (`05-logistic-regression`) · 3.2 precision, recall, ROC AUC (`06-metrics`) |
| 4 | `ai/04-neural-networks` | 4.1 scalar autograd (`07-autograd`) · 4.2 an MLP in numpy (`08-mlp`) |
| 5 | `ai/05-text` | 5.1 a BPE tokenizer (`09-bpe-tokenizer`) · 5.2 TF-IDF and PPMI embeddings (`10-embeddings`) |
| 6 | `ai/06-transformers` | 6.1 a bigram language model (`11-bigram`) · 6.2 attention and a transformer block (`12-attention`) |
| 7 | `ai/07-llms` | 7.1 decoding: temperature, top-k, top-p (`13-sampling`) · 7.2 an eval harness (`14-eval-harness`) |
| 8 | `ai/08-capstone` | 8.1 RAG with BM25, citations and refusals (`15-rag`) |

### Concurrency — threads, locks and atomics (C, C++17, Rust)

For any software engineer. Every lab comes in C11 with POSIX threads, C++17 with `std::thread`,
and Rust; `make` builds the C and C++ versions with ThreadSanitizer, so a data race fails the lab
even when the result happens to be right, and a watchdog turns a deadlock into a failure. See
[`labs/concurrency/README.md`](labs/concurrency/README.md) for the lab workflow.

| Module | Folder | Labs (`labs/concurrency/`) |
| --- | --- | --- |
| 0 | `concurrency/00-threads` | 0.1 a parallel histogram: a data race loses counts, per-thread results fix it (`00-histogram`) |
| 1 | `concurrency/01-mutex` | 1.1 a bank: one mutex per account, lock ordering, a consistent snapshot (`01-bank`) |
| 2 | `concurrency/02-condvar` | 2.1 a bounded blocking queue: two condition variables, close and drain (`02-blocking-queue`) |
| 3 | `concurrency/03-rwlock` | 3.1 a writer-preferring reader-writer lock from a mutex and two condition variables, guarding a config table (`03-rwlock`) |
| 4 | `concurrency/04-thread-pool` | 4.1 a fixed-size thread pool: `wait` that counts running tasks, tasks that submit tasks, draining shutdown, futures in C++ (`04-thread-pool`) |
| 5 | `concurrency/05-atomics` | 5.1 a test-and-test-and-set spinlock and a seqlock with explicit memory orders (`05-spin-seqlock`) |
| 6 | `concurrency/06-lock-free` | 6.1 a Treiber stack with a tagged head; the ABA problem replayed step by step (`06-lockfree-stack`) |
| 7 | `concurrency/07-performance` | 7.1 a sharded counter with one cache line per shard; `make bench` measures false sharing (`07-sharded-counter`) |
| 8 | `concurrency/08-capstone` | 8.1 capstone: a sharded read-through cache with single-flight loads (`08-cache`) |

### AI agents in development — Claude Code and the Claude models (Python, offline)

How to use coding agents effectively and economically: which tasks to hand over, choosing the
model and effort per task, writing a brief with a check, the explore → plan → implement → check
→ commit cycle, reading the diff instead of trusting the summary, context and the prompt cache,
subagents and routing, permission rules and prompt injection, and measuring whether it helps.
The lessons draw on Anthropic's engineering posts and Claude Code docs, Karpathy, Simon Willison,
Kent Beck, Harper Reed, Addy Osmani, Hamel Husain, METR and DORA. Prices are the Claude API list
prices of December 2026. See [`labs/agents/README.md`](labs/agents/README.md).

| Module | Folder | Labs (`labs/agents/`) |
| --- | --- | --- |
| 0 | `agents/00-foundations` | 0.1 the agent loop with a scripted model: tool errors as text, max turns, budget, stuck detection (`00-agent-loop`) |
| 1 | `agents/01-models-cost` | 1.1 request cost with cache and batch; cost per accepted result per model and effort (`01-cost-model`) |
| 2 | `agents/02-briefing` | 2.1 lint a task brief and a CLAUDE.md (`02-brief-lint`) |
| 3 | `agents/03-cycle` | 3.1 a plan of small steps: check, two corrections, clear with a lesson, escalate (`03-plan-loop`) |
| 4 | `agents/04-verification` | 4.1 a diff guard: skipped or deleted tests, removed asserts, scope, secrets, new deps (`04-diff-guard`) |
| 5 | `agents/05-context` | 5.1 a workday replayed with the prompt cache: TTL, /clear, compaction (`05-session-cost`) |
| 6 | `agents/06-delegation` | 6.1 route task types to model + effort; one agent vs a lead with parallel workers (`06-task-router`) |
| 7 | `agents/07-safety` | 7.1 allow / ask / deny rules replayed on a session with a prompt injection (`07-permissions`) |
| 8 | `agents/08-capstone` | 8.1 two weeks of agent tasks: minutes saved, dollars per merged change, perception gap (`08-worklog`) |
| – | `agents/worked-example` | One feature from request to merge: prompts, models, real diffs and tests, cost per session (`worked-example`) |
| – | `agents/recorded-session` | The same feature done by real Claude Code runs: vague prompt, good brief, full plan; cost and acceptance checks (`recorded-session`) |

### English — one phrase a day

`english/today` shows one collocation or phrase per day (rotating from 2026-12-22, by the
reader's local date), with two examples read aloud by the browser's own voices, a shadowing
loop, record-and-compare, and a review of the phrases from 1, 3, 7, 14 and 30 days ago.
`english/library` lists the days so far; `english/shadowing` teaches the technique.

The phrases live in `src/data/english-phrases.json`, generated by `scripts/english/build.py`
from the topic lists in `scripts/english/phrases_*.py`. **Append new phrases at the end only**:
the day number is the index, so inserting would shift every later day.

### Chinese — from scratch

| Module | Folder | Content |
| --- | --- | --- |
| 0 | `chinese/00-pinyin` | pinyin, the four tones, tone sandhi, a tone drill, characters and Sino-Vietnamese readings |
| 1–8 | `chinese/01-greetings` … `chinese/08-plans` | a topic lesson (vocabulary, grammar, dialogue) and a practice page (role-play, listening, word order, say it) |
| 9 | `chinese/09-capstone` | a speaking room with five role-play scenarios, a one-minute self-introduction |

Speech uses the Web Speech API (`speechSynthesis`, and `SpeechRecognition` where the browser
has it) and `MediaRecorder`; everything stays in the browser. The components are in
`src/components/lang/` and the styles in `src/styles/lang.css`.

## Project layout

```
src/
├── pages/index.astro        # landing page (custom, outside the Starlight layout)
├── content/docs/            # lessons (MDX); folder = sidebar group, file name = URL
│   ├── introduction.mdx
│   ├── bsp/NN-topic/NN-lesson.mdx
│   ├── dsa/NN-topic/NN-lesson.mdx
│   ├── rtos/NN-topic/NN-lesson.mdx
│   ├── system-design/NN-topic/NN-lesson.mdx
│   ├── business-analysis/NN-topic/NN-lesson.mdx
│   ├── ai/NN-topic/NN-lesson.mdx
│   ├── concurrency/NN-topic/NN-lesson.mdx
│   ├── agents/NN-topic/NN-lesson.mdx
│   ├── english/                 # index, today, library, shadowing
│   └── chinese/NN-topic/NN-lesson.mdx
├── components/              # Quiz, Checkpoint, LabPageTitle (lab info strip), diagrams/ (themed SVG figures), lang/ (speech, daily phrase, dialogue, drills)
├── data/english-phrases.json # the daily English phrases (generated, see scripts/english)
├── styles/                  # tokens.css (design tokens), docs.css (Starlight theme)
├── langs/                   # syntax highlighting for BitBake and device tree
└── redirects.mjs            # old page paths → current paths
labs/dsa/                    # starter code, tests and solutions for the DSA labs
labs/rtos/                   # Cortex-M firmware, expected output and solutions for the RTOS labs
labs/system-design/          # Python starter code, tests and solutions for the system design labs
labs/business-analysis/      # data, starter queries and a checker for the BA SQL lab
labs/ai/                     # Python + numpy starter code, tests and solutions for the AI labs
labs/concurrency/            # C, C++ and Rust starter code, tests and solutions for the concurrency labs
labs/agents/                 # Python starter code, tests and solutions for the AI agents labs (offline fakes)
scripts/english/             # source lists and the generator for the English phrases
labs/ci.sh                   # CI check: every solution passes, every starter fails (see below)
astro.config.mjs             # site config and sidebar
```

## Lab CI

`.github/workflows/labs.yml` runs on every change under `labs/`. For each lab it checks that the
reference solution passes its tests **and** that the untouched starter code fails them (a starter
that passes would mean the tests check nothing). Twelve jobs: DSA in C, DSA in C++ (C++17, built
with g++ and again with clang++; both languages with ASan/UBSan, plus ThreadSanitizer for the ring buffer), DSA in Rust (plus clippy), DSA in Python, the FreeRTOS labs and the Zephyr labs under
QEMU, the system design labs, the business analysis SQL lab, the AI labs, the AI agents labs, and the concurrency labs (C, C++ and Rust; C and C++ under ThreadSanitizer and again under ASan/UBSan, with gcc and clang). The BSP labs need a full Yocto build and are not run in CI. Run the same checks locally:

```bash
labs/ci.sh dsa-c      # or dsa-cpp, dsa-rust, dsa-python, rtos, zephyr, system-design, business-analysis, ai, agents,
                      # concurrency-c, concurrency-cpp, concurrency-rust
```

## Development

Requires Node.js 22+.

```bash
npm install
npm run dev       # http://localhost:4321/A-Website-To-Learn/
npm run build     # static site in dist/
npm run preview
```

Every push to `main` builds the site and deploys it to GitHub Pages
(`.github/workflows/deploy.yml`).

## UI tests

`.github/workflows/ui.yml` runs Playwright tests (`tests/ui/`) in Chromium against the built site
on every change to the site:

- **Accessibility:** axe, WCAG 2.1 A and AA, on one page of each kind in both themes, plus every
  tab of the landing-page console.
- **Lab progress:** marking a lab done shows a check mark in the sidebar and the counts on the
  landing page; bad stored data breaks nothing.
- **Landing page:** console tabs (mouse, arrow keys, auto-rotation), reveal on scroll, nothing
  hidden with reduced motion or without JavaScript, the theme toggle.
- **Layout and keyboard:** no sideways scrolling from 320 to 1440 px, a focus ring on every tab
  stop, the skip link.

```bash
npx playwright install chromium   # once
npm run test:ui                   # builds the site, then runs the tests
```

On a failure, CI uploads the HTML report as the `playwright-report` artifact.

## Writing content

See the contributing page on the site (`src/content/docs/contributing.mdx`). In short:

- Add an `.mdx` file to a module folder; it appears in the sidebar automatically.
- Lab pages add a `lab:` block to the frontmatter (`duration`, `level`, `requires`) and use the
  `Checkpoint` and `Quiz` components.
- Diagrams are SVG components in `src/components/diagrams/<track>/`, drawn inside `Figure` with the `.dg-*` classes of
  `docs.css`, so they follow the light/dark theme.
- Folder and file names are English, lowercase, hyphenated; page titles and text are Vietnamese.

## Design

Typography: Be Vietnam Pro (UI and headings), Source Serif 4 (editorial accents), JetBrains Mono
(code), all self-hosted with full Vietnamese glyph coverage. One accent colour (copper) on warm
graphite neutrals, dark theme by default, light theme available. Tokens live in
`src/styles/tokens.css`.
