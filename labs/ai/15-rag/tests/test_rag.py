import math
import unittest

from docs import DOCS, QUESTIONS
from rag import REFUSAL, Index, answer, bm25, build_prompt, chunk, evaluate, recall_at_k, retrieve

TEXT = "Một hai ba. Bốn năm. Sáu bảy tám chín. Mười."


class TestChunk(unittest.TestCase):
    def test_chunks_with_overlap(self):
        self.assertEqual(chunk(TEXT, 5, 1), ["Một hai ba. Bốn năm.", "Bốn năm.", "Sáu bảy tám chín. Mười."])
        self.assertEqual(chunk(TEXT, 5, 0), ["Một hai ba. Bốn năm.", "Sáu bảy tám chín. Mười."])
        self.assertEqual(chunk(TEXT, 100, 1), [TEXT])
        self.assertEqual(chunk("Một câu rất dài vượt giới hạn.", 3, 1), ["Một câu rất dài vượt giới hạn."])

    def test_every_sentence_is_kept(self):
        for text in DOCS.values():
            joined = " ".join(chunk(text, 25, 1))
            for word in text.split():
                self.assertIn(word, joined)


class TestBm25(unittest.TestCase):
    def test_by_hand(self):
        idx = Index({"a": "trà đào. trà trà sen.", "b": "cà phê sữa."}, max_words=2, overlap=0)
        # chunks: "trà đào." (2 words), "trà trà sen." (3), "cà phê sữa." (3); avgdl 8/3
        s = bm25("trà", idx)
        idf = math.log(1 + (3 - 2 + 0.5) / (2 + 0.5))
        want0 = idf * 1 * 2.5 / (1 + 1.5 * (0.25 + 0.75 * 2 / (8 / 3)))
        want1 = idf * 2 * 2.5 / (2 + 1.5 * (0.25 + 0.75 * 3 / (8 / 3)))
        self.assertAlmostEqual(s[0], want0)
        self.assertAlmostEqual(s[1], want1)
        self.assertEqual(s[2], 0.0)
        self.assertEqual(bm25("của và", idx), [0.0, 0.0, 0.0])  # stopwords only
        self.assertEqual(retrieve("trà", idx, 3), [1, 0, 2])

    def test_recall(self):
        idx = Index(DOCS)
        self.assertGreaterEqual(recall_at_k(QUESTIONS, idx, 3), 0.95)


class TestAnswers(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.idx = Index(DOCS)

    def test_prompt(self):
        ids = retrieve("Điểm Mây có hạn bao lâu?", self.idx, 2)
        p = build_prompt("Điểm Mây có hạn bao lâu?", self.idx, ids)
        lines = p.split("\n")
        self.assertTrue(lines[0].startswith("Bạn là trợ lý của Cà phê Mây."))
        self.assertIn(REFUSAL, lines[1])
        self.assertEqual(lines[2], "")
        self.assertTrue(lines[3].startswith("[1] (thanh-vien) "))
        self.assertTrue(lines[4].startswith("[2] ("))
        self.assertEqual(lines[-2:], ["", "Câu hỏi: Điểm Mây có hạn bao lâu?"])

    def test_answer_and_cite(self):
        text, doc = answer("Món đặt trước được giữ ở kệ bao lâu?", self.idx)
        self.assertEqual(doc, "dat-truoc")
        self.assertIn("10 phút", text)
        self.assertTrue(text.endswith("[1]"))
        self.assertEqual(answer("Wifi của quán mật khẩu là gì?", self.idx), (REFUSAL, None))

    def test_evaluation(self):
        r = evaluate(QUESTIONS, self.idx)
        self.assertGreaterEqual(r["answered"], 0.9)
        self.assertGreaterEqual(r["refused"], 0.75)
        strict = evaluate(QUESTIONS, self.idx, min_coverage=0.9)
        self.assertEqual(strict["refused"], 1.0)  # refuses everything it should...
        self.assertLess(strict["answered"], r["answered"])  # ...and some it should not
