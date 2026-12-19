"""Given: 100 000 keys on 10 nodes, then 11, then 10 again; and a skewed workload."""
import random

from sharding import counts, mod_n_node, moved_fraction, node_for, partition_of, rebalance

keys = [f"user:{i}" for i in range(100_000)]
ten = [f"node-{i}" for i in range(10)]
eleven = ten + ["node-10"]
P = 256

t10, _ = rebalance([None] * P, ten)
t11, moves = rebalance(t10, eleven)
print("adding an 11th node to 10:")
print(f"  hash mod N            {100 * moved_fraction(keys, lambda k: mod_n_node(k, ten), lambda k: mod_n_node(k, eleven)):5.1f} % of keys move")
print(f"  {P} fixed partitions  {100 * moved_fraction(keys, lambda k: node_for(k, t10), lambda k: node_for(k, t11)):5.1f} % of keys move"
      f"  ({len(moves)} partitions, all to node-10: {all(m[2] == 'node-10' for m in moves)})")
print(f"  the least possible    {100 / 11:5.1f} %")

without3 = [n for n in eleven if n != "node-3"]
t10b, moves = rebalance(t11, without3)
print("\nremoving node-3 from 11:")
print(f"  {len(moves)} partitions move, all from node-3: {all(m[1] == 'node-3' for m in moves)};"
      f" {100 * moved_fraction(keys, lambda k: node_for(k, t11), lambda k: node_for(k, t10b)):.1f} % of keys")
c = counts(t10b)
print(f"  partitions per node: {min(c.values())}..{max(c.values())}")
per_node = counts(node_for(k, t10b) for k in keys)
print(f"  keys per node: {min(per_node.values())}..{max(per_node.values())}")

rng = random.Random(1)
weights = [1 / (i + 1) ** 1.1 for i in range(len(keys))]
traffic = counts(partition_of(k, P) for k in rng.choices(keys, weights, k=200_000))
hot = traffic.most_common(1)[0]
print("\nZipf traffic (s = 1.1) over the same keys:")
print(f"  busiest partition {hot[0]} gets {100 * hot[1] / 200_000:.1f} % of requests"
      f" (an even share is {100 / P:.2f} %): partitioning spreads keys, not hot keys")
