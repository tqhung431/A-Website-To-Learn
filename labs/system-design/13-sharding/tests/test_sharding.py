import unittest

from sharding import counts, mod_n_node, moved_fraction, node_for, partition_of, rebalance

KEYS = [f"k{i}" for i in range(20_000)]


def nodes(n):
    return [f"n{i}" for i in range(n)]


class RebalanceTest(unittest.TestCase):
    def test_initial_assignment_is_balanced(self):
        a, moves = rebalance([None] * 64, nodes(5))
        self.assertEqual(sorted(counts(a).values()), [12, 13, 13, 13, 13])
        self.assertEqual(len(moves), 64)
        self.assertEqual(moves[0], (0, None, "n0"))

    def test_balanced_is_left_alone(self):
        a, _ = rebalance([None] * 64, nodes(4))
        again, moves = rebalance(a, nodes(4))
        self.assertEqual((again, moves), (a, []))

    def test_adding_a_node_moves_only_to_it(self):
        a, _ = rebalance([None] * 256, nodes(10))
        b, moves = rebalance(a, nodes(11))
        self.assertEqual(len(moves), 23)  # 256 // 11
        self.assertTrue(all(new == "n10" for _, _, new in moves))
        self.assertTrue(all(b[p] == a[p] for p in range(256) if b[p] != "n10"))
        self.assertLessEqual(max(counts(b).values()) - min(counts(b).values()), 1)

    def test_removing_a_node_moves_only_its_partitions(self):
        a, _ = rebalance([None] * 256, nodes(11))
        rest = [n for n in nodes(11) if n != "n4"]
        b, moves = rebalance(a, rest)
        self.assertEqual(len(moves), counts(a)["n4"])
        self.assertTrue(all(old == "n4" for _, old, _ in moves))
        self.assertNotIn("n4", b)
        self.assertLessEqual(max(counts(b).values()) - min(counts(b).values()), 1)

    def test_nodes_already_holding_more_keep_the_extra(self):
        a = ["x"] * 5 + ["y"] * 3  # 8 partitions, 2 nodes: 4 each
        _, moves = rebalance(a, ["x", "y"])
        self.assertEqual(moves, [(4, "x", "y")])
        a = ["x"] * 5 + ["y"] * 4  # 9 partitions: x keeps 5, nothing moves
        self.assertEqual(rebalance(a, ["x", "y"])[1], [])
        a = ["x"] * 4 + ["y"] * 5  # y has the extra one: it keeps it too
        self.assertEqual(rebalance(a, ["x", "y"])[1], [])

    def test_deterministic(self):
        a, _ = rebalance([None] * 100, nodes(7))
        self.assertEqual(rebalance(a, nodes(9)), rebalance(list(a), nodes(9)))


class KeysTest(unittest.TestCase):
    def test_node_for_uses_the_partition(self):
        a, _ = rebalance([None] * 32, nodes(4))
        self.assertEqual(node_for("hello", a), a[partition_of("hello", 32)])

    def test_moved_fraction(self):
        self.assertEqual(moved_fraction(["a", "b", "c", "d"], lambda k: 1,
                                        lambda k: 1 if k in "ab" else 2), 0.5)

    def test_partitions_move_about_one_nth_and_mod_n_almost_all(self):
        a, _ = rebalance([None] * 256, nodes(10))
        b, _ = rebalance(a, nodes(11))
        part = moved_fraction(KEYS, lambda k: node_for(k, a), lambda k: node_for(k, b))
        naive = moved_fraction(KEYS, lambda k: mod_n_node(k, nodes(10)),
                               lambda k: mod_n_node(k, nodes(11)))
        self.assertLess(abs(part - 1 / 11), 0.02)
        self.assertGreater(naive, 0.85)


if __name__ == "__main__":
    unittest.main()
