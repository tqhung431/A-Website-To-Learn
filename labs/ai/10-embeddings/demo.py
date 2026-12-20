"""Keyword search with TF-IDF, then word neighbours from embeddings."""
import numpy as np

from corpus import MENU, sentences
from embed import build_vocab, cooccurrence, most_similar, ppmi, search, svd_embeddings, tfidf

names = list(MENU)
docs = [MENU[k].split() for k in names]
vocab = build_vocab(docs)
M = tfidf(docs, vocab)
print("TF-IDF search over 9 menu descriptions")
for q in ("bánh giòn", "cà_phê ngọt", "đồ_uống mát không cafein"):
    v = tfidf([q.split()], vocab)[0]
    hits = search(v, M, 3) if v.any() else []
    print(f"  {q!r:28} -> {', '.join(names[i] for i in hits) or '(no word of the query is in any description)'}")

sents = sentences()
vocab = build_vocab(sents, min_count=3)
C = cooccurrence(sents, vocab, window=2)
print(f"\nembeddings: {len(sents)} sentences, {len(vocab)} words, co-occurrence {C.shape}, PPMI, SVD to 8 dims")
for raw, label in ((C, "raw counts"), (ppmi(C), "PPMI")):
    E = svd_embeddings(raw, 8)
    print(f"  from {label}:")
    for w in ("matcha", "espresso", "tiramisu", "tỉnh_táo"):
        print(f"    {w:<10} -> {', '.join(most_similar(w, E, vocab, 4))}")
