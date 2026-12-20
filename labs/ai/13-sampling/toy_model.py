"""Given: a tiny "language model" over words, so decoding can be studied without a GPU.

It is a word bigram model learned from a few sentences, which returns logits (scores before
softmax) for the next word, exactly the interface of a real LLM: tokens in, one logit per
vocabulary entry out. "<s>" starts a reply, "</s>" ends it.
"""
import numpy as np

SENTENCES = """
quán mở cửa từ sáu giờ sáng đến mười giờ tối
quán mở cửa cả cuối tuần
bạn có thể đặt trước qua app và đến lấy tại quầy
bạn có thể đổi khung giờ trước giờ lấy mười lăm phút
bạn có thể huỷ đơn trong app trước khi quán làm món
món của bạn sẽ được giữ ở quầy mười phút
món của bạn sẽ được làm lại nếu bị đổ
cà phê sữa đá là món bán chạy nhất
cà phê muối là món mới của quán
trà đào cam sả là món được thích nhất buổi chiều
""".strip().split("\n")

VOCAB = ["<s>", "</s>"] + sorted({w for s in SENTENCES for w in s.split()})
INDEX = {w: i for i, w in enumerate(VOCAB)}


def _table():
    N = np.full((len(VOCAB), len(VOCAB)), 0.002)
    for s in SENTENCES:
        ws = ["<s>"] + s.split() + ["</s>"]
        for a, b in zip(ws, ws[1:]):
            N[INDEX[a], INDEX[b]] += 1
    return np.log(N / N.sum(axis=1, keepdims=True))


LOGITS = _table()


def next_logits(tokens):
    """Logits for the word after the list of words `tokens` (only the last one matters here)."""
    return LOGITS[INDEX[tokens[-1]]].copy()
