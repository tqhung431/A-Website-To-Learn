"""Given: fake backend servers for the tests and the demo.

mode "ok" answers 200 with its name, "slow" does the same after `delay` seconds,
"error" answers 500, "drop" closes the connection without answering. /healthz answers
200 in "ok" and "slow" and 503 otherwise. Change .mode while it runs to break or fix it.
"""
import asyncio

from httpmini import HttpError, Response, close, encode_response, read_request


class FakeBackend:
    def __init__(self, name, mode="ok", delay=0.0):
        self.name = name
        self.mode = mode
        self.delay = delay
        self.requests = 0  # requests other than /healthz
        self.health_checks = 0
        self.port = None
        self.server = None

    async def start(self):
        self.server = await asyncio.start_server(self._serve, "127.0.0.1", 0)
        self.port = self.server.sockets[0].getsockname()[1]
        return self

    async def stop(self):
        self.server.close()
        await self.server.wait_closed()

    async def _serve(self, reader, writer):
        try:
            req = await read_request(reader)
            if req.target == "/healthz":
                self.health_checks += 1
                ok = self.mode in ("ok", "slow")
                resp = Response(200 if ok else 503, {}, b"ok\n" if ok else b"unhealthy\n")
            else:
                self.requests += 1
                if self.mode == "drop":
                    return
                if self.mode == "slow":
                    await asyncio.sleep(self.delay)
                if self.mode == "error":
                    resp = Response(500, {"x-backend": self.name}, b"boom\n")
                else:
                    resp = Response(200, {"x-backend": self.name}, f"{self.name}\n".encode())
            writer.write(encode_response(resp))
            await writer.drain()
        except (HttpError, OSError):
            pass
        finally:
            await close(writer)


def closed_port():
    """A port on 127.0.0.1 that nothing listens on (connections are refused)."""
    import socket

    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]
