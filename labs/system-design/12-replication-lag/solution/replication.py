"""Lab 6.1: read replicas, replication lag, and session guarantees.

The primary numbers every write with a log sequence number (LSN) and appends it to its log.
Each replica applies the log in order, `lag` seconds behind. A replica's `applied_lsn` says
exactly how far it has got: it holds every write up to that LSN and none after.

Reading from a replica is cheap but may be stale. The router keeps, per client session, the
LSNs that client has written and read, and only sends a read to a replica that has caught up
far enough (else to the primary):

  read your writes   the replica has applied the session's last write
  monotonic reads    the replica has applied what the session's earlier reads saw, so time
                     never goes backwards for that client
"""
import dataclasses
import random
import time


@dataclasses.dataclass
class Entry:
    lsn: int
    at: float
    key: str
    value: object


class Primary:
    """Given."""

    def __init__(self, clock=time.monotonic):
        self.clock = clock
        self.log = []  # log[i].lsn == i + 1
        self.data = {}  # key -> (value, lsn of the write)

    @property
    def applied_lsn(self):
        return len(self.log)

    def write(self, key, value):
        lsn = len(self.log) + 1
        self.log.append(Entry(lsn, self.clock(), key, value))
        self.data[key] = (value, lsn)
        return lsn

    def get(self, key):
        return self.data.get(key, (None, 0))


class Replica:
    def __init__(self, primary, lag, name="replica", clock=time.monotonic):
        """Given."""
        self.primary = primary
        self.lag = lag
        self.name = name
        self.clock = clock
        self.applied_lsn = 0
        self.data = {}

    def catch_up(self):
        """Apply, in order, every log entry written at least `lag` seconds ago."""
        now = self.clock()
        log = self.primary.log
        while self.applied_lsn < len(log):
            e = log[self.applied_lsn]
            if e.at + self.lag > now:
                break
            self.data[e.key] = (e.value, e.lsn)
            self.applied_lsn += 1

    def get(self, key):
        """(value, lsn of the write) as of now on this replica; (None, 0) if never written."""
        self.catch_up()
        return self.data.get(key, (None, 0))


@dataclasses.dataclass
class Session:
    """What the router remembers about one client (in a cookie or a token)."""
    last_write: int = 0
    last_read: int = 0


class Router:
    MODES = ("primary", "any", "read_your_writes", "monotonic", "session")

    def __init__(self, primary, replicas, rng=None):
        """Given."""
        self.primary = primary
        self.replicas = replicas
        self.rng = rng or random.Random()
        self.reads = {"primary": 0, "replica": 0}

    def write(self, session, key, value):
        """Writes go to the primary; remember the LSN in the session."""
        lsn = self.primary.write(key, value)
        session.last_write = max(session.last_write, lsn)
        return lsn

    def _pick(self, min_lsn):
        """A random replica that has applied at least min_lsn (after catch_up()), or None."""
        for r in self.replicas:
            r.catch_up()
        ok = [r for r in self.replicas if r.applied_lsn >= min_lsn]
        return self.rng.choice(ok) if ok else None

    def read(self, session, key, mode="session"):
        """Read `key` with the guarantee `mode`:
          primary           always the primary
          any               any replica, however stale
          read_your_writes  a replica that has session.last_write, else the primary
          monotonic         a replica that has session.last_read, else the primary
          session           both
        Afterwards session.last_read is at least the LSN the chosen node had applied.
        Counts the read in self.reads."""
        if mode == "primary":
            node = self.primary
        elif mode == "any":
            node = self._pick(0)
        else:
            need = 0
            if mode in ("read_your_writes", "session"):
                need = session.last_write
            if mode in ("monotonic", "session"):
                need = max(need, session.last_read)
            node = self._pick(need) or self.primary
        result = node.get(key)
        session.last_read = max(session.last_read, node.applied_lsn)
        self.reads["primary" if node is self.primary else "replica"] += 1
        return result
