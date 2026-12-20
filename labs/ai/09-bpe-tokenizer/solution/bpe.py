"""Lab 5.1: byte-pair encoding (BPE), the way GPT-style models cut text into tokens.

Start from single characters. Repeatedly find the most frequent pair of adjacent symbols in the
corpus and merge it into one new symbol; the list of merges, in order, is the tokenizer.
Frequent words end up as one token, rare words as a few pieces, and no word is ever "unknown".

Words are split on whitespace and every word ends with the marker END, so a token can tell a
word ending ("ng" + END in "hàng") from the middle of a word.
"""
from collections import Counter

END = "</w>"


def word_counts(text):
    """Given: {word as a tuple of characters plus END: how many times it appears}."""
    return Counter(tuple(w) + (END,) for w in text.split())


def pair_counts(words):
    """Counter of adjacent symbol pairs, each counted as many times as its word appears."""
    pairs = Counter()
    for w, c in words.items():
        for a, b in zip(w, w[1:]):
            pairs[(a, b)] += c
    return pairs


def merge_pair(words, pair):
    """A new {word: count} in which every occurrence of pair (left to right, no overlap) is one symbol."""
    a, b = pair
    out = Counter()
    for w, c in words.items():
        new, i = [], 0
        while i < len(w):
            if i + 1 < len(w) and w[i] == a and w[i + 1] == b:
                new.append(a + b)
                i += 2
            else:
                new.append(w[i])
                i += 1
        out[tuple(new)] += c
    return out


def train(text, num_merges):
    """The list of merges (pairs), most useful first. Stops early when no pair occurs twice.

    On a tie in frequency take the smallest pair in Python's ordering, so results are repeatable.
    """
    words = word_counts(text)
    merges = []
    for _ in range(num_merges):
        counts = pair_counts(words)
        if not counts:
            break
        best = min(counts, key=lambda p: (-counts[p], p))
        if counts[best] < 2:
            break
        merges.append(best)
        words = merge_pair(words, best)
    return merges


def encode_word(word, merges):
    """Tokens of one word (without spaces), END included in the last token.

    Apply merges by rank: while some adjacent pair is in merges, merge the pair with the lowest
    rank (the one learned first) everywhere in the word.
    """
    rank = {p: i for i, p in enumerate(merges)}
    symbols = tuple(word) + (END,)
    while True:
        cands = [(rank[p], p) for p in zip(symbols, symbols[1:]) if p in rank]
        if not cands:
            return list(symbols)
        _, best = min(cands)
        symbols = next(iter(merge_pair(Counter({symbols: 1}), best)))


def encode(text, merges):
    """Given: the tokens of every word of text, one list."""
    return [t for w in text.split() for t in encode_word(w, merges)]


def decode(tokens):
    """Text back from tokens: join them and turn every END into a space (no trailing space)."""
    return "".join(tokens).replace(END, " ").strip()
