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
    # TODO: for every line, seq = BOUNDARY + line + BOUNDARY; for every adjacent pair (a, b) add 1
    # to N[stoi[a], stoi[b]].
    raise NotImplementedError("count_bigrams")


def to_probs(N, alpha=1.0):
    """Row-normalised probabilities with add-alpha smoothing: (N + alpha) / row sums.

    alpha > 0 means no pair has probability 0, so a new name never gets an infinite loss.
    """
    raise NotImplementedError("to_probs")


def nll(lines, P, stoi):
    """Average negative log-likelihood per predicted character (the final boundary counts too).

    For "ab": the pairs are (., a), (a, b), (b, .), so 3 predictions. Lower is better; a uniform
    model over V symbols scores log(V). exp(nll) is the perplexity: "as unsure as a fair die
    with that many sides".
    """
    # TODO: sum -log P[stoi[a], stoi[b]] over every pair of every line and divide by the number of pairs.
    raise NotImplementedError("nll")


def sample(P, itos, rng, temperature=1.0, max_len=40):
    """One name: start at BOUNDARY, draw the next character until BOUNDARY comes back (or max_len).

    Temperature reshapes a row before drawing: p ** (1 / temperature), renormalised. Below 1 the
    likely characters get likelier; above 1 the distribution flattens.
    """
    # TODO: i = 0; loop: row = P[i] ** (1 / temperature); row /= row.sum();
    # i = rng.choice(len(row), p=row); stop at 0, else append itos[i].
    raise NotImplementedError("sample")
