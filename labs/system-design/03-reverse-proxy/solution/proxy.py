"""Lab 1.2: an HTTP reverse proxy (layer 7 load balancer) in front of a Pool.

serve() and forward() are given; you write handle(): pick a backend, forward with a
timeout, report the result to the pool, and retry on another backend when that is safe.
"""
import asyncio

from httpmini import (
    HttpError,
    close,
    encode_request,
    encode_response,
    error,
    fetch,
    read_request,
    read_response,
)

# RFC 9110: sending these twice has the same effect as sending them once.
IDEMPOTENT = {"GET", "HEAD", "PUT", "DELETE", "OPTIONS"}


async def forward(b, req):
    """Given: send req to backend b on a new connection and read its response."""
    reader, writer = await asyncio.open_connection(b.host, b.port)
    try:
        headers = {**req.headers, "host": f"{b.host}:{b.port}"}
        writer.write(encode_request(type(req)(req.method, req.target, headers, req.body)))
        await writer.drain()
        return await read_response(reader)
    finally:
        await close(writer)


async def handle(pool, req, timeout=1.0, attempts=2):
    """Answer one client request.

    - Try up to `attempts` DIFFERENT backends, but retry only idempotent methods.
    - Each try: pick (excluding the ones tried), track it, forward within `timeout`.
    - A response from the backend is returned (with a "via: lab-proxy" header) and
      reported: ok if its status is below 500.
    - A timeout or a connection/protocol error is reported as a failure.
    - Nothing to pick at the first try: 503. Every try failed: 504 if the last one
      timed out, else 502.
    """
    tried = []
    last = None
    for _ in range(attempts):
        b = pool.pick(exclude=tried)
        if b is None:
            break
        tried.append(b)
        try:
            with pool.track(b):
                resp = await asyncio.wait_for(forward(b, req), timeout)
        except TimeoutError:  # before OSError: TimeoutError is a subclass of it
            pool.report(b, False)
            last = 504
        except (OSError, HttpError):
            pool.report(b, False)
            last = 502
        else:
            pool.report(b, resp.status < 500)
            resp.headers["via"] = "lab-proxy"
            return resp
        if req.method not in IDEMPOTENT:
            break
    if last is None:
        return error(503, "no backend available")
    return error(last, "Gateway Timeout" if last == 504 else "Bad Gateway")


async def http_probe(b, timeout=0.5):
    """Given: the active health check: GET /healthz must answer 200 in time."""
    try:
        return (await fetch(b.host, b.port, "GET", "/healthz", timeout=timeout)).status == 200
    except (OSError, HttpError, TimeoutError):
        return False


async def serve(pool, host="127.0.0.1", port=0, timeout=1.0, attempts=2, check_every=None,
                probe=http_probe):
    """Given: start the proxy; with check_every (seconds) also run the health checks.

    Returns the asyncio server; its .checker task (or None) stops with server.close().
    """
    async def client(reader, writer):
        try:
            try:
                req = await read_request(reader)
            except HttpError:
                resp = error(400, "Bad Request")
            else:
                resp = await handle(pool, req, timeout, attempts)
            writer.write(encode_response(resp))
            await writer.drain()
        except OSError:
            pass
        finally:
            await close(writer)

    async def checker():
        while True:
            await pool.check_all(probe)
            await asyncio.sleep(check_every)

    server = await asyncio.start_server(client, host, port)
    server.checker = asyncio.create_task(checker()) if check_every else None
    if server.checker:
        orig_close = server.close

        def close_all():
            server.checker.cancel()
            orig_close()
        server.close = close_all
    return server
