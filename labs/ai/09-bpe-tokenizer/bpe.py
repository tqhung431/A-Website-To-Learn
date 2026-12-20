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
    # TODO: for every word and count, for every i, add count to (word[i], word[i + 1]).
    raise NotImplementedError("pair_counts")


def merge_pair(words, pair):
    """A new {word: count} in which every occurrence of pair (left to right, no overlap) is one symbol."""
    # TODO: for every word build a new tuple: walk i from 0; if (w[i], w[i + 1]) == pair append
    # w[i] + w[i + 1] and skip two, else append w[i] and skip one. Counts carry over.
    raise NotImplementedError("merge_pair")


def train(text, num_merges):
    """The list of merges (pairs), most useful first. Stops early when no pair occurs twice.

    On a tie in frequency take the smallest pair in Python's ordering, so results are repeatable.
    """
    # TODO: words = word_counts(text); repeat: counts = pair_counts(words); pick
    # min(counts, key=lambda p: (-counts[p], p)); stop if its count is < 2; append it and merge.
    raise NotImplementedError("train")


def encode_word(word, merges):
    """Tokens of one word (without spaces), END included in the last token.

    Apply merges by rank: while some adjacent pair is in merges, merge the pair with the lowest
    rank (the one learned first) everywhere in the word.
    """
    # TODO: rank = {pair: i for i, pair in enumerate(merges)}; symbols = list(word) + [END];
    # loop: find the adjacent pair with the smallest rank (skip pairs not in rank); if none, stop;
    # else merge it with merge_pair({tuple(symbols): 1}, pair) or by hand.
    raise NotImplementedError("encode_word")


def encode(text, merges):
    """Given: the tokens of every word of text, one list."""
    return [t for w in text.split() for t in encode_word(w, merges)]


def decode(tokens):
    """Text back from tokens: join them and turn every END into a space (no trailing space)."""
    raise NotImplementedError("decode")
