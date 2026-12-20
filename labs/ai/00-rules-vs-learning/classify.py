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
    # TODO: lowercase the text, then return re.findall(r"\w+", ...): \w matches letters with
    # diacritics too, so "Cà phê ngon!" becomes ["cà", "phê", "ngon"].
    raise NotImplementedError("tokenize")


def rule_classify(text):
    """1 if the review has more positive than negative words, else 0 (a tie counts as 1).

    "không" right before a word flips it: "không ngon" counts as one negative word.
    """
    # TODO: walk the tokens with their index; for a word in POSITIVE_WORDS add +1 and for one in
    # NEGATIVE_WORDS add -1, but multiply by -1 when the token before it is "không".
    # Return 1 if the total is >= 0, else 0.
    raise NotImplementedError("rule_classify")


def accuracy(predictions, labels):
    """Fraction of predictions equal to the label (0.0 to 1.0)."""
    # TODO: count the matches and divide by the number of labels; raise ValueError when the two
    # lists have different lengths or are empty.
    raise NotImplementedError("accuracy")


def train_naive_bayes(texts, labels):
    """Learn a score for every word from labelled reviews.

    Returns {"scores": {word: float}, "prior": float}:
      scores[w] = log P(w | positive) - log P(w | negative), with add-one smoothing:
                  P(w | class) = (count of w in that class + 1) / (words in that class + V)
                  where V is the number of distinct words in all the texts;
      prior     = log(number of positive reviews / number of negative reviews).
    """
    # TODO: count each word per class (collections.Counter helps), the total words per class and
    # the reviews per class, then fill in the two formulas above for every word in the vocabulary.
    raise NotImplementedError("train_naive_bayes")


def nb_classify(text, model):
    """1 if prior + the sum of the scores of the review's words is >= 0, else 0.

    A word never seen in training adds nothing.
    """
    # TODO: add model["prior"] and model["scores"].get(w, 0.0) for every token.
    raise NotImplementedError("nb_classify")
