"""Given: simulated sentences about the menu, already split into words.

Vietnamese words can be several syllables ("cà phê"); a word segmenter (pyvi, VnCoreNLP) joins
them with "_" so that "cà_phê" is one token. These sentences come pre-segmented.

Nothing here says which drinks are alike. The embeddings have to find it from the company the
words keep: coffee drinks appear next to "đắng", "tỉnh_táo"; tea next to "thanh", "mát".
"""
import random

GROUPS = {
    "cà phê": (["espresso", "bạc_xỉu", "cà_phê_sữa", "americano", "cà_phê_muối"],
               ["đắng", "đậm", "tỉnh_táo", "cafein", "rang", "thơm_khói"], "sáng"),
    "trà": (["trà_đào", "trà_vải", "matcha", "trà_sen", "trà_ô_long"],
            ["thanh", "mát", "nhẹ", "hương_hoa", "giải_nhiệt", "thơm_lá"], "chiều"),
    "bánh": (["croissant", "tiramisu", "bông_lan", "bánh_chuối", "cookie"],
             ["ngọt", "mềm", "bơ", "giòn", "no_bụng", "kem"], "xế"),
}
TEMPLATES = [
    "{item} có vị {a} và {b}",
    "khách thích {item} vì {a}",
    "{item} hợp với buổi {time}",
    "mình gọi {item} , thấy {a} , hơi {b}",
    "{item} của quán rất {a}",
    "buổi {time} uống {item} cho {a}",
]
FILLER = ["hôm_nay", "quán", "ly", "nhân_viên", "mang_đi", "đặt_trước", "app"]


def sentences(n=900, seed=7):
    rng = random.Random(seed)
    out = []
    for _ in range(n):
        items, words, time = GROUPS[rng.choice(list(GROUPS))]
        a, b = rng.sample(words, 2)
        s = rng.choice(TEMPLATES).format(item=rng.choice(items), a=a, b=b, time=time).split()
        if rng.random() < 0.3:
            s.insert(rng.randrange(len(s) + 1), rng.choice(FILLER))
        out.append(s)
    return out


MENU = {
    "espresso": "cà_phê nguyên_chất đắng đậm cafein cao",
    "bạc_xỉu": "cà_phê sữa nhiều sữa ít cà_phê ngọt",
    "cà_phê_muối": "cà_phê kem muối mặn béo đậm",
    "trà_đào": "trà đen đào miếng sả mát",
    "matcha": "bột trà_xanh nhật sữa tươi đá",
    "trà_sen": "trà xanh ướp sen thanh nhẹ nóng",
    "tiramisu": "bánh kem mascarpone cà_phê cacao ngọt mềm",
    "croissant": "bánh bơ giòn nhiều lớp nướng",
    "cookie": "bánh quy bơ socola giòn ngọt",
}
