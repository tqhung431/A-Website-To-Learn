import unittest

import numpy as np

from corpus import GROUPS, MENU, sentences
from embed import build_vocab, cooccurrence, most_similar, ppmi, search, svd_embeddings, tfidf


class TestTfidf(unittest.TestCase):
    def test_vocab(self):
        self.assertEqual(build_vocab([["b", "a"], ["a", "c"]]), ["a", "b", "c"])
        self.assertEqual(build_vocab([["b", "a"], ["a", "c"]], min_count=2), ["a"])

    def test_by_hand(self):
        docs = [["trà", "đào"], ["trà", "sen"], []]
        vocab = ["sen", "trà", "đào"]
        M = tfidf(docs, vocab)
        idf_rare = np.log(4 / 2) + 1
        idf_common = np.log(4 / 3) + 1
        want = np.array([0, idf_common, idf_rare]) / np.hypot(idf_common, idf_rare)
        np.testing.assert_allclose(M[0], want)
        np.testing.assert_allclose(M[2], 0)
        self.assertGreater(M[0, 2], M[0, 1])  # the rarer word weighs more

    def test_search(self):
        docs = [MENU[k].split() for k in MENU]
        vocab = build_vocab(docs)
        M = tfidf(docs, vocab)
        q = tfidf([["giòn", "bơ"]], vocab)[0]
        names = list(MENU)
        self.assertEqual({names[i] for i in search(q, M, 2)}, {"croissant", "cookie"})
        q = tfidf([["mascarpone"]], vocab)[0]
        self.assertEqual(names[search(q, M, 1)[0]], "tiramisu")


class TestEmbeddings(unittest.TestCase):
    def test_cooccurrence(self):
        C = cooccurrence([["a", "b", "c"]], ["a", "b", "c"], window=1)
        np.testing.assert_array_equal(C, [[0, 1, 0], [1, 0, 1], [0, 1, 0]])
        C2 = cooccurrence([["a", "b", "c"]], ["a", "b", "c"], window=2)
        self.assertEqual(C2[0, 2], 1)
        np.testing.assert_array_equal(C2, C2.T)

    def test_ppmi(self):
        C = np.array([[0.0, 2.0], [2.0, 0.0]])
        np.testing.assert_allclose(ppmi(C), [[0, np.log(2)], [np.log(2), 0]])
        self.assertTrue((ppmi(np.array([[5.0, 1.0], [1.0, 5.0]])) >= 0).all())

    def test_similar_drinks_end_up_close(self):
        sents = sentences()
        vocab = build_vocab(sents, min_count=3)
        E = svd_embeddings(ppmi(cooccurrence(sents, vocab, window=2)), 8)
        self.assertEqual(E.shape, (len(vocab), 8))
        hits = total = 0
        for items, _, _ in GROUPS.values():
            for it in items:
                near = most_similar(it, E, vocab, 3)
                self.assertNotIn(it, near)  # the word itself is not its own neighbour
                hits += sum(n in items for n in near)
                total += 3
        self.assertGreater(hits / total, 0.8)
