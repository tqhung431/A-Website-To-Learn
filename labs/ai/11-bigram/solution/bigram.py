"""Lab 6.1: the smallest language model: the next character depends only on the current one.

Every name is wrapped in a boundary token "." at both ends, so the model also learns how names
start (". -> c") and end ("a -> ."). Training is counting; generating is sampling one character
at a time from the row of the current character. A transformer predicts the next token too,
only from the whole context instead of one character.
"""
import numpy as np

BOUNDARY = "."


def build_vocab(lines):
    """Given: (itos, stoi): BOUNDARY first, then every character of the lines, sorted."""
    chars = sorted(set("".join(lines)) - {BOUNDARY})
    itos = [BOUNDARY] + chars
    return itos, {c: i for i, c in enumerate(itos)}


def count_bigrams(lines, stoi):
    """(V, V) int matrix: N[i, j] = how often character j follows character i (boundaries included)."""
    V = len(stoi)
    N = np.zeros((V, V), dtype=np.int64)
    for line in lines:
        seq = BOUNDARY + line + BOUNDARY
        for a, b in zip(seq, seq[1:]):
            N[stoi[a], stoi[b]] += 1
    return N


def to_probs(N, alpha=1.0):
    """Row-normalised probabilities with add-alpha smoothing: (N + alpha) / row sums.

    alpha > 0 means no pair has probability 0, so a new name never gets an infinite loss.
    """
    P = N.astype(float) + alpha
    return P / P.sum(axis=1, keepdims=True)


def nll(lines, P, stoi):
    """Average negative log-likelihood per predicted character (the final boundary counts too).

    For "ab": the pairs are (., a), (a, b), (b, .), so 3 predictions. Lower is better; a uniform
    model over V symbols scores log(V). exp(nll) is the perplexity: "as unsure as a fair die
    with that many sides".
    """
    total, n = 0.0, 0
    for line in lines:
        seq = BOUNDARY + line + BOUNDARY
        for a, b in zip(seq, seq[1:]):
            total -= np.log(P[stoi[a], stoi[b]])
            n += 1
    return total / n


def sample(P, itos, rng, temperature=1.0, max_len=40):
    """One name: start at BOUNDARY, draw the next character until BOUNDARY comes back (or max_len).

    Temperature reshapes a row before drawing: p ** (1 / temperature), renormalised. Below 1 the
    likely characters get likelier; above 1 the distribution flattens.
    """
    out, i = [], 0
    while len(out) < max_len:
        row = P[i] ** (1.0 / temperature)
        row = row / row.sum()
        i = int(rng.choice(len(row), p=row))
        if i == 0:
            break
        out.append(itos[i])
    return "".join(out)
