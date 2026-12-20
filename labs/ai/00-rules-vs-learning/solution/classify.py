"""Lab 0.1: a hand-written rule against a classifier that learns its rules from data.

Both read a review and answer 1 (positive) or 0 (negative). The rule uses two word lists that a
person wrote; the learned classifier (naive Bayes) counts, in labelled reviews, how much more
often each word appears in positive reviews than in negative ones.
"""
import math
import re

# Given: the words a person would think of first.
POSITIVE_WORDS = {"ngon", "thơm", "nhanh", "tuyệt", "thân", "thiện"}
NEGATIVE_WORDS = {"dở", "nhạt", "chậm", "nguội", "đắt"}


def tokenize(text):
    """Lowercase words (Vietnamese syllables) of text, without punctuation."""
    return re.findall(r"\w+", text.lower())


def rule_classify(text):
    """1 if the review has more positive than negative words, else 0 (a tie counts as 1).

    "không" right before a word flips it: "không ngon" counts as one negative word.
    """
    words = tokenize(text)
    score = 0
    for i, w in enumerate(words):
        s = 1 if w in POSITIVE_WORDS else -1 if w in NEGATIVE_WORDS else 0
        if s and i > 0 and words[i - 1] == "không":
            s = -s
        score += s
    return 1 if score >= 0 else 0


def accuracy(predictions, labels):
    """Fraction of predictions equal to the label (0.0 to 1.0)."""
    if len(predictions) != len(labels) or not labels:
        raise ValueError("need two non-empty lists of the same length")
    return sum(p == y for p, y in zip(predictions, labels)) / len(labels)


def train_naive_bayes(texts, labels):
    """Learn a score for every word from labelled reviews.

    Returns {"scores": {word: float}, "prior": float}:
      scores[w] = log P(w | positive) - log P(w | negative), with add-one smoothing:
                  P(w | class) = (count of w in that class + 1) / (words in that class + V)
                  where V is the number of distinct words in all the texts;
      prior     = log(number of positive reviews / number of negative reviews).
    """
    from collections import Counter

    counts = {0: Counter(), 1: Counter()}
    docs = {0: 0, 1: 0}
    for text, y in zip(texts, labels):
        counts[y].update(tokenize(text))
        docs[y] += 1
    vocab = set(counts[0]) | set(counts[1])
    v = len(vocab)
    tot = {c: sum(counts[c].values()) for c in (0, 1)}
    scores = {
        w: math.log((counts[1][w] + 1) / (tot[1] + v)) - math.log((counts[0][w] + 1) / (tot[0] + v))
        for w in vocab
    }
    return {"scores": scores, "prior": math.log(docs[1] / docs[0])}


def nb_classify(text, model):
    """1 if prior + the sum of the scores of the review's words is >= 0, else 0.

    A word never seen in training adds nothing.
    """
    total = model["prior"] + sum(model["scores"].get(w, 0.0) for w in tokenize(text))
    return 1 if total >= 0 else 0
