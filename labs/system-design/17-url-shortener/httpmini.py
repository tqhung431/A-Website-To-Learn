"""Given (as in Lab 1.2): just enough HTTP/1.1 for the lab: one request per connection, Content-Length
bodies only (no chunked encoding, no keep-alive). Header names are kept in lower case.
"""
import asyncio
from dataclasses import dataclass, field

MAX_HEAD = 16 * 1024
REASONS = {200: "OK", 201: "Created", 301: "Moved Permanently", 302: "Found",
           400: "Bad Request", 404: "Not Found", 405: "Method Not Allowed",
           413: "Content Too Large", 429: "Too Many Requests", 500: "Internal Server Error",
           502: "Bad Gateway", 503: "Service Unavailable", 504: "Gateway Timeout"}


class HttpError(Exception):
    """The peer sent something that is not the HTTP we expect, or closed too early."""


@dataclass
class Request:
    method: str
    target: str
    headers: dict = field(default_factory=dict)
    body: bytes = b""


@dataclass
class Response:
    status: int
    headers: dict = field(default_factory=dict)
    body: bytes = b""


async def _read_head(reader):
    try:
        head = await reader.readuntil(b"\r\n\r\n")
    except (asyncio.IncompleteReadError, asyncio.LimitOverrunError) as e:
        raise HttpError("connection closed or header too large") from e
    if len(head) > MAX_HEAD:
        raise HttpError("header too large")
    lines = head.decode("latin-1").split("\r\n")[:-2]
    headers = {}
    for line in lines[1:]:
        name, sep, value = line.partition(":")
        if not sep:
            raise HttpError(f"bad header line {line!r}")
        headers[name.strip().lower()] = value.strip()
    return lines[0], headers


async def _read_body(reader, headers):
    try:
        n = int(headers.get("content-length", "0"))
        return await reader.readexactly(n) if n else b""
    except (ValueError, asyncio.IncompleteReadError) as e:
        raise HttpError("bad or short body") from e


async def read_request(reader):
    start, headers = await _read_head(reader)
    parts = start.split(" ")
    if len(parts) != 3 or not parts[2].startswith("HTTP/1."):
        raise HttpError(f"bad request line {start!r}")
    return Request(parts[0], parts[1], headers, await _read_body(reader, headers))


async def read_response(reader):
    start, headers = await _read_head(reader)
    parts = start.split(" ", 2)
    if len(parts) < 2 or not parts[0].startswith("HTTP/1.") or not parts[1].isdigit():
        raise HttpError(f"bad status line {start!r}")
    return Response(int(parts[1]), headers, await _read_body(reader, headers))


def _encode(start, headers, body):
    headers = {**headers, "content-length": str(len(body)), "connection": "close"}
    head = start + "\r\n" + "".join(f"{k}: {v}\r\n" for k, v in headers.items()) + "\r\n"
    return head.encode("latin-1") + body


def encode_request(req):
    return _encode(f"{req.method} {req.target} HTTP/1.1", req.headers, req.body)


def encode_response(resp):
    return _encode(f"HTTP/1.1 {resp.status} {REASONS.get(resp.status, 'Unknown')}", resp.headers,
                   resp.body)


def error(status, text):
    """A small plain-text response, for errors the proxy produces itself."""
    return Response(status, {"content-type": "text/plain"}, f"{status} {text}\n".encode())


async def close(writer):
    writer.close()
    try:
        await writer.wait_closed()
    except OSError:
        pass


async def fetch(host, port, method="GET", target="/", body=b"", timeout=5.0, headers=None):
    """A tiny client: one request, one response."""
    async def go():
        reader, writer = await asyncio.open_connection(host, port)
        try:
            h = {"host": f"{host}:{port}", **(headers or {})}
            writer.write(encode_request(Request(method, target, h, body)))
            await writer.drain()
            return await read_response(reader)
        finally:
            await close(writer)
    return await asyncio.wait_for(go(), timeout)
