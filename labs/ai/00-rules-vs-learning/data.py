"""Given: simulated customer reviews of Cà phê Mây, labelled 1 (positive) or 0 (negative).

Each review is two or three fragments. Some fragments carry an obvious word ("ngon", "dở"),
many do not ("sẽ quay lại", "đợi gần nửa tiếng"): that is where hand-written rules fail.
About 4 % of labels are flipped, as in real data where people click the wrong star.
"""
import random

POSITIVE = [
    "cà phê ngon", "trà đào thơm", "nhân viên thân thiện", "giao nhanh", "sẽ quay lại",
    "đáng tiền", "đậm vị đúng kiểu", "lấy món không phải chờ", "bạc xỉu tuyệt vời",
    "app đặt trước rất tiện", "ly to uống đã", "quán sạch sẽ", "nhạc nhẹ dễ chịu",
    "đặt trước rồi ghé lấy liền", "giá hợp lý", "rất ổn",
]
NEGATIVE = [
    "cà phê dở", "trà nhạt", "nhân viên khó chịu", "giao chậm", "không quay lại nữa",
    "không ngon", "đợi gần nửa tiếng", "đá tan hết", "ly bị đổ", "app báo lỗi thanh toán",
    "đắt so với chất lượng", "món ra sai", "hết món mà vẫn cho đặt", "cà phê nguội",
    "bàn dơ", "không đáng tiền",
]
NEUTRAL = [
    "mình gọi cà phê sữa", "quán ở Lê Lợi", "đặt qua app lúc sáng", "đi cùng đồng nghiệp",
    "hôm nay trời nóng", "lần đầu ghé", "mua mang đi", "chi nhánh Trần Duy Hưng",
]


def make_reviews(n, seed):
    """n reviews as a list of (text, label); the same seed gives the same reviews."""
    rng = random.Random(seed)
    out = []
    for _ in range(n):
        label = 1 if rng.random() < 0.6 else 0
        pool = POSITIVE if label else NEGATIVE
        parts = rng.sample(pool, rng.choice((1, 2)))
        if rng.random() < 0.7:
            parts.insert(rng.randrange(len(parts) + 1), rng.choice(NEUTRAL))
        if rng.random() < 0.1:  # a mixed review: one fragment from the other side
            other = NEGATIVE if label else POSITIVE
            parts.append(rng.choice(other))
        text = ", ".join(parts)
        text = text[0].upper() + text[1:] + rng.choice((".", "!", "", " :)" if label else " :("))
        if rng.random() < 0.04:
            label = 1 - label
        out.append((text, label))
    return out


def train_test():
    """Given: 600 reviews to learn from and 300 different ones to measure on."""
    return make_reviews(600, seed=1), make_reviews(300, seed=2)
