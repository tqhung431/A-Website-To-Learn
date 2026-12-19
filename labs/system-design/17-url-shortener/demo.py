"""Given: a load test of the shortener, in one process.

  make demo               create 1000 links, read them 20 000 times (Zipf), then abuse
  make demo ARGS=--serve  just run the service on 127.0.0.1:8080 (try it with curl)
"""
import asyncio
import json
import random
import sys
import time

from httpmini import fetch
from shortener import Shortener, serve


def zipf_choices(items, n, s=1.1, seed=1):
    rng = random.Random(seed)
    weights = [1 / (i + 1) ** s for i in range(len(items))]
    return rng.choices(items, weights, k=n)


async def phase(name, port, requests, concurrency):
    """Run (method, target, body, headers) requests with `concurrency` at a time."""
    statuses = {}
    latencies = []
    queue = list(reversed(requests))

    async def worker():
        while queue:
            method, target, body, headers = queue.pop()
            t = time.perf_counter()
            resp = await fetch("127.0.0.1", port, method, target, body, headers=headers)
            latencies.append(time.perf_counter() - t)
            statuses[resp.status] = statuses.get(resp.status, 0) + 1
            if resp.status == 201:
                created.append(json.loads(resp.body)["code"])
    created = []
    start = time.perf_counter()
    await asyncio.gather(*(worker() for _ in range(concurrency)))
    took = time.perf_counter() - start
    latencies.sort()
    p = lambda q: 1000 * latencies[min(len(latencies) - 1, int(q * len(latencies)))]
    print(f"{name:34s} {len(requests):6d} req  {len(requests) / took:7.0f} req/s"
          f"  p50 {p(0.5):5.1f} ms  p99 {p(0.99):5.1f} ms  {dict(sorted(statuses.items()))}")
    return created


async def main():
    svc = Shortener(cache_size=200)
    server = await serve(svc, port=8080 if "--serve" in sys.argv else 0)
    port = server.sockets[0].getsockname()[1]
    if "--serve" in sys.argv:
        print(f"listening on http://127.0.0.1:{port}  (Ctrl-C to stop)")
        async with server:
            await server.serve_forever()
    creates = [("POST", "/links", json.dumps({"url": f"https://example.com/page/{i}"}).encode(),
                {"x-client-id": f"client-{i % 100}"}) for i in range(1000)]
    codes = await phase("create 1000 links, 100 clients", port, creates, 20)
    reads = [("GET", f"/{c}", b"", None) for c in zipf_choices(codes, 20_000)]
    await phase("20 000 redirects, Zipf", port, reads, 50)
    m = svc.metrics.counters
    print(f"{'':34s} cache hit ratio {100 * m['cache_hit'] / (m['cache_hit'] + m['cache_miss']):.1f} %"
          f" with 200 of 1000 links cached; {svc.store.reads} database reads")
    junk = [("GET", f"/{c}", b"", None) for c in ("nope", "zzzzzzzzzzzz", "!!", "0")] * 50
    await phase("200 unknown codes", port, junk, 20)
    abuse = [("POST", "/links", json.dumps({"url": "https://spam.example/x"}).encode(),
              {"x-client-id": "spammer"})] * 200
    await phase("one client creates 200 links", port, abuse, 20)
    server.close()
    await server.wait_closed()


asyncio.run(main())
