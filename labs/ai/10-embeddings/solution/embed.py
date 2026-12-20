"""Lab 5.2: text as vectors, twice.

1. TF-IDF: one dimension per word. A word scores high in a document when it is frequent there
   and rare elsewhere. Good for keyword search; "trà" and "matcha" share nothing.
2. Embeddings from co-occurrence: count which words appear near which, reweight with PPMI, and
   compress with SVD to a few dense dimensions. Words used in similar contexts get similar vectors.
"""
import numpy as np


def build_vocab(docs, min_count=1):
    """Sorted list of the words that appear at least min_count times in docs (lists of tokens)."""
    from collections import Counter

    c = Counter(w for d in docs for w in d)
    return sorted(w for w, n in c.items() if n >= min_count)


def tfidf(docs, vocab):
    """(len(docs), len(vocab)) matrix; every row scaled to length 1 (all-zero rows stay zero).

    tf(w, d)  = count of w in d / number of tokens of d
    idf(w)    = log((1 + N) / (1 + df(w))) + 1, where N = number of docs and df(w) = docs containing w
    value     = tf * idf. Words not in vocab are ignored.
    """
    index = {w: i for i, w in enumerate(vocab)}
    M = np.zeros((len(docs), len(vocab)))
    for r, d in enumerate(docs):
        for w in d:
            if w in index:
                M[r, index[w]] += 1
        if d:
            M[r] /= len(d)
    df = (M > 0).sum(axis=0)
    idf = np.log((1 + len(docs)) / (1 + df)) + 1
    M = M * idf
    return normalize_rows(M)


def normalize_rows(M):
    """Given: every non-zero row divided by its Euclidean norm."""
    n = np.linalg.norm(M, axis=1, keepdims=True)
    return M / np.where(n == 0, 1.0, n)


def search(query_vec, M, k):
    """Indices of the k rows of M most similar to query_vec by cosine, best first (ties: lower index)."""
    q = np.asarray(query_vec, dtype=float)
    nq = np.linalg.norm(q)
    scores = M @ q / (nq if nq else 1.0)
    return np.argsort(-scores, kind="stable")[:k].tolist()


def cooccurrence(sentences, vocab, window=2):
    """Symmetric (V, V) matrix: C[i, j] = how often word j appears within `window` words of word i."""
    index = {w: i for i, w in enumerate(vocab)}
    C = np.zeros((len(vocab), len(vocab)))
    for s in sentences:
        ids = [index.get(w) for w in s]
        for p, i in enumerate(ids):
            if i is None:
                continue
            for q in range(max(0, p - window), min(len(s), p + window + 1)):
                if q != p and ids[q] is not None:
                    C[i, ids[q]] += 1
    return C


def ppmi(C):
    """Positive pointwise mutual information: max(0, log(P(i, j) / (P(i) P(j)))), 0 where C is 0.

    P(i, j) = C[i, j] / C.sum(), P(i) = row sum / C.sum(), P(j) = column sum / C.sum().
    PMI is high when two words meet more often than chance; frequent words like "quán" stop dominating.
    """
    total = C.sum()
    pi = C.sum(axis=1, keepdims=True) / total
    pj = C.sum(axis=0, keepdims=True) / total
    with np.errstate(divide="ignore"):
        pmi = np.log((C / total) / (pi * pj))
    return np.where(C > 0, np.maximum(pmi, 0.0), 0.0)


def svd_embeddings(M, dim):
    """Dense word vectors (V, dim): the first dim columns of U * S from np.linalg.svd(M)."""
    U, S, _ = np.linalg.svd(M)
    return U[:, :dim] * S[:dim]


def most_similar(word, E, vocab, k=3):
    """The k other words whose vectors have the highest cosine with word's vector, best first."""
    index = {w: i for i, w in enumerate(vocab)}
    N = normalize_rows(E)
    scores = N @ N[index[word]]
    order = [i for i in np.argsort(-scores, kind="stable") if i != index[word]]
    return [vocab[i] for i in order[:k]]
