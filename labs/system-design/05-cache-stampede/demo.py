"""Given: 1000 requests hit a key the moment it expires. How many database loads?"""
import asyncio

from stampede import SingleFlight


async def main():
    loads = 0

    async def query():
        nonlocal loads
        loads += 1
        await asyncio.sleep(0.05)  # a 50 ms database query
        return "row"

    cache = {}

    async def naive_get(key):
        if key not in cache:
            cache[key] = await query()
        return cache[key]

    await asyncio.gather(*(naive_get("home") for _ in range(1000)))
    print(f"plain cache-aside:  {loads:4} loads for 1000 concurrent misses")

    loads = 0
    cache.clear()
    sf = SingleFlight()

    async def sf_get(key):
        if key not in cache:
            cache[key] = await sf.do(key, query)
        return cache[key]

    await asyncio.gather(*(sf_get("home") for _ in range(1000)))
    print(f"with single flight: {loads:4} load")


asyncio.run(main())
