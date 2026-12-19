"""Lab 7.2: leader election with a lease, and fencing tokens.

Several workers want one of them to be the leader (to run the cron jobs, to own a shard).
They ask a lease store — in practice etcd, ZooKeeper, Consul, or a row in a database with
compare-and-set — for a lease that expires after `ttl` seconds unless renewed. The store
gives each new lease a larger *fencing token*.

A lease alone does not make two leaders impossible: a leader can be paused (GC, a VM
migration, swapping) or have a slow clock, and act after its lease is gone. So the resource
the leader writes to checks the token and refuses any token lower than one it has seen
(Martin Kleppmann, "How to do distributed locking", 2016).
"""
import dataclasses
import time


@dataclasses.dataclass
class Lease:
    holder: str
    token: int
    expires_at: float


class LeaseStore:
    """One linearizable place that grants leases, on its own clock."""

    def __init__(self, clock=time.monotonic):
        """Given."""
        self.clock = clock
        self.leases = {}  # name -> Lease (possibly expired)
        self.last_token = {}  # name -> the last token handed out

    def holder(self, name):
        """Given: who holds the lease now, or None."""
        lease = self.leases.get(name)
        return lease.holder if lease and lease.expires_at > self.clock() else None

    def acquire(self, name, who, ttl):
        """Grant the lease to `who` if nobody holds it (or it has expired): a new token,
        one more than the last one ever handed out for this name. Returns the token, or
        None if someone else holds it."""
        # TODO: If holder(name) is not None, return None. Else token = last_token + 1 (from 0),
        # TODO: store it in last_token, leases[name] = Lease(who, token, now + ttl); return token.
        raise NotImplementedError("acquire")

    def renew(self, name, who, token, ttl):
        """Extend the lease to now + ttl, only if `who` still holds it with this token and
        it has not expired. Returns True if renewed."""
        # TODO: lease = leases.get(name); require lease, holder == who, token == token and not
        # TODO: expired; then expires_at = now + ttl.
        raise NotImplementedError("renew")

    def release(self, name, who, token):
        """Give the lease up early (a clean shutdown), if it is still ours."""
        # TODO: If renew's conditions hold, expire it now (expires_at = now). Returns True if released.
        raise NotImplementedError("release")


class LocalLease:
    """What the leader itself believes, on its OWN clock, which may run slow by up to
    `max_drift` (0.1 = 10 %). It counts from when it *sent* the request, which is at or
    before the moment the store started the ttl."""

    def __init__(self, sent_at_local, ttl, max_drift=0.0):
        """Given."""
        self.sent_at_local = sent_at_local
        self.ttl = ttl
        self.max_drift = max_drift

    def valid(self, local_now):
        """True while the lease is surely still held: before sent_at + ttl * (1 - max_drift)
        on the local clock."""
        # TODO: return local_now < sent_at_local + ttl * (1 - max_drift)
        raise NotImplementedError("valid")


class FencedResource:
    """The thing leaders write to (a storage service, a database table). It remembers the
    highest token it has seen and refuses writes with a lower one."""

    def __init__(self, fencing=True):
        """Given. fencing=False accepts every write, for comparison."""
        self.fencing = fencing
        self.data = {}
        self.highest = 0
        self.rejected = 0

    def write(self, key, value, token):
        """Store the value unless fencing is on and token < highest seen. Returns True if
        stored (and raises `highest` to token)."""
        # TODO: With fencing and token < highest: rejected += 1, return False.
        # TODO: Else highest = max(highest, token), data[key] = value, return True.
        raise NotImplementedError("write")
