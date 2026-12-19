"""Given: what retries and crashes do, with and without the tools of this lab."""
import json
import random

from idempotency import IdempotencyStore, connect, consume, handle, place_order, relay, tx

rng = random.Random(1)


def payments(n=1000, lost=0.3, with_key=True):
    """The server charges the card, but 30 % of responses are lost on the way back; the
    client retries (up to 3 times) until it gets an answer."""
    store = IdempotencyStore(connect())
    charges = 0

    def charge(body):
        nonlocal charges
        charges += 1
        return {"charged": body["amount"]}
    for i in range(n):
        for attempt in range(4):
            key = f"pay-{i}" if with_key else f"pay-{i}-{attempt}"
            handle(store, key, {"amount": 100}, charge)
            if rng.random() >= lost:
                break
    return charges


print("1000 payments, 30 % of responses lost, client retries:")
print(f"  no idempotency key   {payments(with_key=False):5d} charges")
print(f"  idempotency key      {payments(with_key=True):5d} charges")


def orders(n=1000, crash=0.1, outbox=True, dedup=True):
    """Place n orders of 1 item; the process crashes with probability `crash` at its
    weakest point. Returns (events lost, deliveries, items reserved)."""
    db, inbox = connect(), connect()
    deliveries = []

    def publish(mid, topic, payload):
        deliveries.append((mid, payload))
        if rng.random() < crash:  # crash after publishing, before marking the row sent
            raise RuntimeError("crash")
    for i in range(n):
        if outbox:
            place_order(db, f"o{i}", "book", 1)
            while True:
                try:
                    relay(db, publish)
                    break
                except RuntimeError:
                    pass  # the relay restarts and goes on from the first unsent row
        else:  # dual write: commit the order, then publish
            with tx(db):
                db.execute("INSERT INTO orders VALUES (?, 'book', 1)", (f"o{i}",))
            if rng.random() < crash:
                continue  # crashed between the commit and the publish: the event is lost
            deliveries.append((i, {"order": f"o{i}", "item": "book", "qty": 1}))
    for mid, payload in deliveries:
        if dedup:
            consume(inbox, mid, payload)
        else:
            with tx(inbox):
                inbox.execute("INSERT INTO reserved VALUES ('book', 1) ON CONFLICT(item)"
                              " DO UPDATE SET qty = qty + 1")
    seen = {json.dumps(p, sort_keys=True) for _, p in deliveries}
    row = inbox.execute("SELECT qty FROM reserved").fetchone()
    return n - len(seen), len(deliveries), row[0] if row else 0


print("\n1000 orders, the process crashes 10 % of the time at the worst moment:")
print("                                 lost  delivered  reserved")
for name, kw in [("commit, then publish", {"outbox": False}),
                 ("outbox, consumer without dedup", {"dedup": False}),
                 ("outbox + dedup by message id", {})]:
    lost, delivered, reserved = orders(**kw)
    print(f"  {name:31s} {lost:4d}  {delivered:9d}  {reserved:8d}")
