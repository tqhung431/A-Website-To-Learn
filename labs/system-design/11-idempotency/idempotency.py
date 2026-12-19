"""Lab 5.2: idempotency keys and the transactional outbox, on sqlite3.

At-least-once delivery (Lab 5.1) and client retries (Lab 3.1) mean the same request can
arrive twice. Two tools make that harmless:

  Idempotency key   the client sends a unique key with a request that changes something
                    (Idempotency-Key header, as in Stripe's API). The server stores the
                    response under that key; a retry with the same key gets the stored
                    response instead of doing the work again.
  Outbox + inbox    a service must update its database AND publish an event. Two writes to
                    two systems cannot be atomic, so write the event to an `outbox` table in
                    the same transaction as the change; a relay publishes it later (at least
                    once), and the consumer remembers which message ids it has processed.
"""
import contextlib
import hashlib
import json
import sqlite3
import time


def connect(path=":memory:"):
    """Given: a connection in autocommit mode; transactions are explicit, with tx()."""
    conn = sqlite3.connect(path, isolation_level=None)
    conn.executescript("""
        CREATE TABLE IF NOT EXISTS idempotency (
            key TEXT PRIMARY KEY, fingerprint TEXT NOT NULL, state TEXT NOT NULL,
            response TEXT, created REAL NOT NULL, locked_until REAL NOT NULL);
        CREATE TABLE IF NOT EXISTS orders (id TEXT PRIMARY KEY, item TEXT, qty INTEGER);
        CREATE TABLE IF NOT EXISTS outbox (
            id INTEGER PRIMARY KEY AUTOINCREMENT, topic TEXT, payload TEXT, sent_at REAL);
        CREATE TABLE IF NOT EXISTS processed (message_id INTEGER PRIMARY KEY);
        CREATE TABLE IF NOT EXISTS reserved (item TEXT PRIMARY KEY, qty INTEGER NOT NULL);
    """)
    return conn


@contextlib.contextmanager
def tx(conn):
    """Given: BEGIN IMMEDIATE (take the write lock now) ... COMMIT, or ROLLBACK on error."""
    conn.execute("BEGIN IMMEDIATE")
    try:
        yield conn
    except BaseException:
        conn.execute("ROLLBACK")
        raise
    conn.execute("COMMIT")


def fingerprint(body):
    """Given: a hash of the request body, independent of key order."""
    return hashlib.sha256(json.dumps(body, sort_keys=True, separators=(",", ":")).encode()
                          ).hexdigest()


class Mismatch(Exception):
    """The key was used before with a different request body."""


class IdempotencyStore:
    def __init__(self, conn, ttl=24 * 3600, lock_timeout=60.0, clock=time.time):
        """Given. `ttl`: how long a key is remembered. `lock_timeout`: how long an
        'in_progress' key belongs to the request that started it (if that request's
        process died, a retry takes the key over after this)."""
        self.conn = conn
        self.ttl = ttl
        self.lock_timeout = lock_timeout
        self.clock = clock

    def begin(self, key, fp):
        """Claim `key` for a request with fingerprint `fp`. Returns
          ("new", None)          the caller owns the key and must complete() or abandon() it
          ("in_progress", None)  another request with this key is being processed
          ("done", response)     the stored response of the request that completed
        Raises Mismatch if the key is known with another fingerprint. An expired key
        (older than ttl) or an abandoned lock (past locked_until) counts as new."""
        # TODO: In one tx(): SELECT fingerprint, state, response, created, locked_until for the key.
        # TODO: No row, an expired row (created + ttl <= now), or an in_progress row whose lock has
        # TODO: run out (locked_until <= now): INSERT OR REPLACE it as in_progress, locked_until =
        # TODO: now + lock_timeout, and return ("new", None). Else a different fingerprint raises
        # TODO: Mismatch; in_progress returns ("in_progress", None); done returns json.loads(response).
        raise NotImplementedError("begin")

    def complete(self, key, response):
        """Store the response (anything JSON can encode) and mark the key done."""
        # TODO: UPDATE ... SET state = 'done', response = json.dumps(response) WHERE key = ?
        raise NotImplementedError("complete")

    def abandon(self, key):
        """The request failed before doing anything: forget the key so a retry can run."""
        # TODO: DELETE the row.
        raise NotImplementedError("abandon")


def handle(store, key, body, work):
    """An HTTP handler for a request that changes something. Returns (status, response).

    422 if the key was used with another body, 409 if a request with this key is still
    running, the stored (status, response) if it completed, else run work(body): store and
    return (200, result), or abandon the key and re-raise if work raises."""
    # TODO: begin(key, fingerprint(body)); Mismatch -> (422, {"error": ...}).
    # TODO: in_progress -> (409, {"error": ...}); done -> tuple(stored), stored being [status, resp].
    # TODO: new -> result = work(body) (on exception: abandon, raise); complete(key, [200, result]).
    raise NotImplementedError("handle")


def place_order(conn, order_id, item, qty):
    """Insert the order and its 'order_placed' event in ONE transaction."""
    # TODO: with tx(conn): INSERT INTO orders, and INSERT INTO outbox (topic, payload) with
    # TODO: topic 'order_placed' and payload json.dumps({"order": order_id, "item", "qty"}).
    raise NotImplementedError("place_order")


def relay(conn, publish, batch=100, clock=time.time):
    """Publish unsent outbox rows in id order: publish(id, topic, payload_dict), then mark
    the row sent. If publish raises, stop (the row stays unsent). Returns how many were sent.

    A crash between publish() and the UPDATE publishes that row again next time: the relay
    is at least once, and consumers must deduplicate by message id."""
    # TODO: SELECT id, topic, payload FROM outbox WHERE sent_at IS NULL ORDER BY id LIMIT batch.
    # TODO: For each: publish(id, topic, json.loads(payload)), then UPDATE sent_at = clock().
    raise NotImplementedError("relay")


def consume(conn, message_id, payload):
    """The consumer (in its own database): reserve stock for an order, once per message id.
    Returns False for a duplicate. The dedup record and the effect are one transaction."""
    # TODO: with tx(conn): INSERT INTO processed (message_id); an sqlite3.IntegrityError means
    # TODO: a duplicate -> return False (the tx rolls back). Then add qty to reserved[item]
    # TODO: (INSERT ... ON CONFLICT(item) DO UPDATE SET qty = qty + excluded.qty); return True.
    raise NotImplementedError("consume")
