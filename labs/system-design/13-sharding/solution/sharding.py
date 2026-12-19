"""Lab 6.2: sharding with fixed partitions, and rebalancing that moves as little as possible.

`hash(key) % N` spreads keys evenly, but changing N moves almost every key. Instead, split
the key space into a fixed number of partitions (say 256, many more than nodes), map keys
to partitions with a hash that never changes, and keep a small table partition -> node.
Adding or removing a node only reassigns some partitions: about 1/N of the data moves.
Elasticsearch, Couchbase, Riak and Kafka (topic partitions) work this way; Redis Cluster
uses 16384 "hash slots".
"""
import collections
import zlib


def partition_of(key, partitions):
    """Given: a stable hash (crc32, not Python's hash(), which changes between runs)."""
    return zlib.crc32(key.encode()) % partitions


def mod_n_node(key, nodes):
    """Given: the naive scheme, for comparison."""
    return nodes[zlib.crc32(key.encode()) % len(nodes)]


def counts(assignment):
    """Given: node -> number of partitions it owns."""
    return collections.Counter(assignment)


def rebalance(assignment, nodes):
    """Reassign partitions so that `nodes` (a list of names) each own P // N or P // N + 1
    of the P partitions, moving as few partitions as possible.

    assignment[p] is the node that owns partition p now (None, or a node not in `nodes`,
    means it must move). Returns (new_assignment, moves) with moves a list of
    (partition, old_node, new_node). Deterministic: the same input gives the same output.
    """
    P, N = len(assignment), len(nodes)
    owned = {n: [] for n in nodes}
    homeless = []
    for p, n in enumerate(assignment):
        owned.get(n, homeless).append(p)
    base, extra = divmod(P, N)
    by_load = sorted(nodes, key=lambda n: (-len(owned[n]), n))
    quota = {n: base + (1 if i < extra else 0) for i, n in enumerate(by_load)}
    for n in nodes:
        while len(owned[n]) > quota[n]:
            homeless.append(owned[n].pop())
    homeless.sort()
    new = list(assignment)
    moves = []
    for n in nodes:
        while len(owned[n]) < quota[n]:
            p = homeless.pop(0)
            owned[n].append(p)
            moves.append((p, assignment[p], n))
            new[p] = n
    return new, moves


def node_for(key, assignment):
    """The node that owns `key`."""
    return assignment[partition_of(key, len(assignment))]


def moved_fraction(keys, before, after):
    """The share of `keys` whose node differs between two functions key -> node."""
    keys = list(keys)
    return sum(before(k) != after(k) for k in keys) / len(keys)
