"""Given: three backends behind your proxy; one is slow, one breaks halfway through.

Run with `make demo` (or `make demo SOL=1`). With `make demo ARGS=--serve` it keeps the proxy on
port 8080 so you can try it with curl: curl -i http://127.0.0.1:8080/
"""
import asyncio
import collections
import sys

from backends import FakeBackend
from httpmini import fetch
from pool import Backend, Pool
from proxy import serve


async def burst(port, n, concurrency):
    sem = asyncio.Semaphore(concurrency)
    statuses, served = collections.Counter(), collections.Counter()

    async def one():
        async with sem:
            r = await fetch("127.0.0.1", port, "GET", "/")
            statuses[r.status] += 1
            served[r.headers.get("x-backend", "-")] += 1
    await asyncio.gather(*(one() for _ in range(n)))
    return dict(sorted(statuses.items())), dict(sorted(served.items()))


async def main():
    fakes = [await FakeBackend("a").start(), await FakeBackend("b", "slow", 0.05).start(),
             await FakeBackend("c").start()]
    pool = Pool([Backend(f.name, "127.0.0.1", f.port) for f in fakes], eject_for=2.0)
    port = 8080 if "--serve" in sys.argv else 0
    server = await serve(pool, "127.0.0.1", port, timeout=0.5, check_every=0.5)
    port = server.sockets[0].getsockname()[1]
    if "--serve" in sys.argv:
        print(f"proxy on http://127.0.0.1:{port}/ (Ctrl-C to stop)")
        await asyncio.Event().wait()

    print("b is slow (50 ms); 300 requests, 20 at a time")
    print("  status:", *(await burst(port, 300, 20)))
    fakes[2].mode = "error"
    print("c now answers 500: the first failures eject it, then it gets nothing")
    print("  status:", *(await burst(port, 300, 20)))
    fakes[2].mode = "ok"
    await asyncio.sleep(0.6)
    print("c is fixed; the next health check brings it back")
    print("  status:", *(await burst(port, 300, 20)))
    server.close()


asyncio.run(main())
