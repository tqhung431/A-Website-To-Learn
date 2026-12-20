"""Lab 8.1: retrieval-augmented generation (RAG), end to end, and its evaluation.

    question -> retrieve the most relevant chunks (BM25) -> build a prompt with numbered sources
             -> generate an answer that cites a source, or says it does not know

The generator here is extractive (it picks the best sentence from the retrieved chunks), so the
lab runs offline and gives the same result every time; build_prompt is exactly what you would
send to an LLM instead. Most RAG failures are retrieval failures, so retrieval is measured on
its own first (recall@k).
"""
import math
import re
import unicodedata
from collections import Counter

from docs import STOPWORDS

REFUSAL = "Mình không tìm thấy thông tin này trong tài liệu của quán."


def tokenize(text):
    """Given: lowercase NFC words."""
    return re.findall(r"\w+", unicodedata.normalize("NFC", text).lower())


def sentences(text):
    """Given: split a document into sentences (after . ! or ? followed by whitespace)."""
    parts = re.split(r"(?<=[.!?])\s+", " ".join(text.split()))
    return [p.strip() for p in parts if p.strip()]


def chunk(text, max_words=40, overlap=1):
    """Group consecutive sentences into chunks of at most max_words words (a single longer sentence
    is a chunk by itself). Each new chunk starts with the last `overlap` sentences of the previous
    one, so an answer split across a boundary still appears whole in one chunk.

    Returns a list of strings (sentences joined by a space). Stop when the last sentence is in a chunk.
    """
    sents = sentences(text)
    out, start = [], 0
    while start < len(sents):
        end, words = start, 0
        while end < len(sents) and (end == start or words + len(sents[end].split()) <= max_words):
            words += len(sents[end].split())
            end += 1
        out.append(" ".join(sents[start:end]))
        if end == len(sents):
            break
        start = max(end - overlap, start + 1)
    return out


class Index:
    """Given: chunks of every document with what BM25 needs."""

    def __init__(self, docs, max_words=40, overlap=1):
        self.chunks = [(doc_id, c) for doc_id, text in docs.items() for c in chunk(text, max_words, overlap)]
        self.tokens = [tokenize(c) for _, c in self.chunks]
        self.df = Counter(w for toks in self.tokens for w in set(toks))
        self.avgdl = sum(len(t) for t in self.tokens) / len(self.tokens)

    def idf(self, w):
        """BM25's idf: rare words weigh more ("hạn" says more than "mây", which is everywhere)."""
        N = len(self.tokens)
        return math.log(1 + (N - self.df[w] + 0.5) / (self.df[w] + 0.5))


def bm25(query, index, k1=1.5, b=0.75):
    """BM25 score of every chunk for the query text (a list, one score per chunk).

    For every distinct query word w not in STOPWORDS, with f = count of w in the chunk, dl = chunk
    length, N = number of chunks:
        idf(w) = log(1 + (N - df(w) + 0.5) / (df(w) + 0.5))      (given: index.idf(w))
        score += idf(w) * f * (k1 + 1) / (f + k1 * (1 - b + b * dl / avgdl))
    f saturates (the 5th "giờ" adds little) and long chunks are penalised a bit.
    """
    q = {w for w in tokenize(query) if w not in STOPWORDS}
    scores = []
    for toks in index.tokens:
        tf = Counter(toks)
        dl = len(toks)
        s = 0.0
        for w in sorted(q):
            f = tf.get(w, 0)
            if f:
                s += index.idf(w) * f * (k1 + 1) / (f + k1 * (1 - b + b * dl / index.avgdl))
        scores.append(s)
    return scores


def retrieve(query, index, k=3):
    """Indices of the k best chunks, best first; ties go to the lower index. Zero scores are kept."""
    s = bm25(query, index)
    return sorted(range(len(s)), key=lambda i: (-s[i], i))[:k]


def recall_at_k(questions, index, k):
    """Of the questions that have a source document, the fraction whose document owns at least one
    of the k retrieved chunks."""
    hits = total = 0
    for q, doc, _ in questions:
        if doc is None:
            continue
        total += 1
        hits += any(index.chunks[i][0] == doc for i in retrieve(q, index, k))
    return hits / total


def build_prompt(question, index, ids):
    """The prompt you would send to an LLM. Exactly:

    Bạn là trợ lý của Cà phê Mây. Chỉ trả lời bằng thông tin trong các nguồn dưới đây và ghi số nguồn, ví dụ [1].
    Nếu các nguồn không có câu trả lời, hãy nói: "<REFUSAL>"
    <empty line>
    [1] (<doc id>) <chunk text>
    [2] ...
    <empty line>
    Câu hỏi: <question>
    """
    head = (
        "Bạn là trợ lý của Cà phê Mây. Chỉ trả lời bằng thông tin trong các nguồn dưới đây và ghi số nguồn, ví dụ [1].\n"
        f'Nếu các nguồn không có câu trả lời, hãy nói: "{REFUSAL}"\n'
    )
    srcs = "\n".join(f"[{n}] ({index.chunks[i][0]}) {index.chunks[i][1]}" for n, i in enumerate(ids, 1))
    return f"{head}\n{srcs}\n\nCâu hỏi: {question}"


def answer(question, index, k=3, min_coverage=0.5):
    """(text, doc id or None). Extractive: among the sentences of the k retrieved chunks, pick the one
    with the highest coverage: the sum of index.idf(w) over the distinct query words w (not
    stopwords) it contains, divided by the same sum over all those query words. Ties go to the
    earlier sentence. If the best coverage is below min_coverage, return (REFUSAL, None).
    Otherwise return (sentence + " [n]", doc id), where n is the position of its chunk among the
    retrieved ones (1 = first).
    """
    q = {w for w in tokenize(question) if w not in STOPWORDS}
    total = sum(index.idf(w) for w in sorted(q))
    best = (0.0, None, None, None)
    for n, i in enumerate(retrieve(question, index, k), 1):
        doc, text = index.chunks[i]
        for s in sentences(text):
            cov = sum(index.idf(w) for w in sorted(q & set(tokenize(s)))) / total if total else 0.0
            if cov > best[0]:
                best = (cov, s, n, doc)
    cov, s, n, doc = best
    if cov < min_coverage:
        return REFUSAL, None
    return f"{s} [{n}]", doc


def evaluate(questions, index, k=3, min_coverage=0.5):
    """Given: {"recall": recall@k, "answered": share of answerable questions answered with the fact,
    "refused": share of unanswerable questions refused, "wrong": list of failing questions}."""
    ok = ref = n_ans = n_un = 0
    wrong = []
    for q, doc, fact in questions:
        text, src = answer(q, index, k, min_coverage)
        if doc is None:
            n_un += 1
            ref += src is None
            if src is not None:
                wrong.append((q, text))
        else:
            n_ans += 1
            good = src == doc and fact.lower() in text.lower()
            ok += good
            if not good:
                wrong.append((q, text))
    return {"recall": recall_at_k(questions, index, k), "answered": ok / n_ans, "refused": ref / n_un, "wrong": wrong}
