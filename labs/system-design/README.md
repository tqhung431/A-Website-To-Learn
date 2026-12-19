# System design labs (Python 3.11+, standard library only)

Starter code, tests and reference solutions for the **System design** track: how to build web
services that stay fast and available under load. Each lab builds one real mechanism (a latency
histogram, load balancing algorithms, a reverse proxy, a cache, a retry budget, a rate limiter, a
job queue, a quorum store, a leader lease, burn-rate alerts, a URL shortener) and measures it.
Everything runs on one machine: simulations use fake clocks and fixed seeds, and the network labs
only use `127.0.0.1`. Nothing to install beyond Python 3.11 or later.
The lessons themselves are on the website (in Vietnamese):
<https://tqhung431.github.io/A-Website-To-Learn/system-design/>

| Folder | Lab | Topic |
| --- | --- | --- |
| `00-latency-histogram/` | 0.1 | Log-linear (HdrHistogram-style) buckets: percentiles in bounded memory, mergeable |
| `01-load-generator/` | 0.2 | Queue simulation, closed vs open loop, coordinated omission, Little's law |
| `02-balancing-algorithms/` | 1.1 | Round robin, least outstanding, power of two choices, consistent hashing |
| `03-reverse-proxy/` | 1.2 | asyncio HTTP reverse proxy: retries, timeouts, outlier ejection, health checks, draining |
| `04-lru-ttl-cache/` | 2.1 | O(1) LRU with TTL, negative caching, jittered expiry, Zipf workload |
| `05-cache-stampede/` | 2.2 | Single flight, probabilistic early refresh (XFetch), stale-while-revalidate |
| `06-retry-budget/` | 3.1 | Backoff with jitter, retry budget, retry-storm simulation |
| `07-circuit-breaker/` | 3.2 | Sliding-window circuit breaker with half-open trials, asyncio bulkhead |
| `08-rate-limiter/` | 4.1 | Sliding window counter, token bucket with Retry-After, per-key limits with LRU |
| `09-load-shedding/` | 4.2 | CoDel queue, AIMD concurrency limit, goodput collapse under overload |
| `10-job-queue/` | 5.1 | SQS-style queue: visibility timeout, receipts, heartbeats, dead-letter queue |
| `11-idempotency/` | 5.2 | Idempotency keys on sqlite3, transactional outbox, deduplicating consumer |
| `12-replication-lag/` | 6.1 | Replicas with lag, read-your-writes and monotonic reads by LSN |
| `13-sharding/` | 6.2 | Fixed partitions, minimal-move rebalance, hash mod N, hot partitions |
| `14-quorum/` | 7.1 | N/R/W quorums, versions, read repair, availability with nodes down |
| `15-leader-lease/` | 7.2 | Lease store, fencing tokens, clock drift, GC pause and partition scenarios |
| `16-slo-burn-rate/` | 8.1 | Per-minute running totals, error budget, multi-window burn-rate alerts |
| `17-url-shortener/` | 9.1 | asyncio URL shortener: base 62, Snowflake ids, cache, rate limits, metrics, load test |

## Workflow

```
NN-name/
├── *.py               # starter code (raise NotImplementedError: fill in the TODOs) and given modules
├── tests/test_*.py    # the tests your code must pass (unittest)
├── solution/          # reference solution: only the files you edit
├── demo.py            # prints something worth looking at once your code works
└── Makefile
```

```bash
cd labs/system-design/00-latency-histogram
make            # run the tests on YOUR code
make SOL=1      # the same tests against the reference solution
make demo       # the demo on your code (make demo SOL=1: on the solution)
```

`labs/ci.sh system-design` checks every lab: the solution must pass and the starter must fail.
