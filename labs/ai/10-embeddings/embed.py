"""Lab 5.2: text as vectors, twice.

1. TF-IDF: one dimension per word. A word scores high in a document when it is frequent there
   and rare elsewhere. Good for keyword search; "trà" and "matcha" share nothing.
2. Embeddings from co-occurrence: count which words appear near which, reweight with PPMI, and
   compress with SVD to a few dense dimensions. Words used in similar contexts get similar vectors.
"""
import numpy as np


def build_vocab(docs, min_count=1):
    """Sorted list of the words that appear at least min_count times in docs (lists of tokens)."""
    raise NotImplementedError("build_vocab")


def tfidf(docs, vocab):
    """(len(docs), len(vocab)) matrix; every row scaled to length 1 (all-zero rows stay zero).

    tf(w, d)  = count of w in d / number of tokens of d
    idf(w)    = log((1 + N) / (1 + df(w))) + 1, where N = number of docs and df(w) = docs containing w
    value     = tf * idf. Words not in vocab are ignored.
    """
    # TODO: fill a count matrix with index = {w: i for i, w in enumerate(vocab)}, divide each row by
    # the document length, df = (counts > 0).sum(axis=0), multiply by idf, then divide every
    # non-zero row by its norm.
    raise NotImplementedError("tfidf")


def normalize_rows(M):
    """Given: every non-zero row divided by its Euclidean norm."""
    n = np.linalg.norm(M, axis=1, keepdims=True)
    return M / np.where(n == 0, 1.0, n)


def search(query_vec, M, k):
    """Indices of the k rows of M most similar to query_vec by cosine, best first (ties: lower index)."""
    # TODO: rows of M have length 1, so cosine is M @ q / |q|. np.argsort(-scores, kind="stable")[:k].
    raise NotImplementedError("search")


def cooccurrence(sentences, vocab, window=2):
    """Symmetric (V, V) matrix: C[i, j] = how often word j appears within `window` words of word i."""
    # TODO: for every position p in every sentence, for every q with 0 < |p - q| <= window, add 1 to
    # C[index[s[p]], index[s[q]]] (skip words not in vocab).
    raise NotImplementedError("cooccurrence")


def ppmi(C):
    """Positive pointwise mutual information: max(0, log(P(i, j) / (P(i) P(j)))), 0 where C is 0.

    P(i, j) = C[i, j] / C.sum(), P(i) = row sum / C.sum(), P(j) = column sum / C.sum().
    PMI is high when two words meet more often than chance; frequent words like "quán" stop dominating.
    """
    raise NotImplementedError("ppmi")


def svd_embeddings(M, dim):
    """Dense word vectors (V, dim): the first dim columns of U * S from np.linalg.svd(M)."""
    # TODO: U, S, _ = np.linalg.svd(M); return U[:, :dim] * S[:dim].
    raise NotImplementedError("svd_embeddings")


def most_similar(word, E, vocab, k=3):
    """The k other words whose vectors have the highest cosine with word's vector, best first."""
    raise NotImplementedError("most_similar")
