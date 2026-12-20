"""Given: drink names to learn from, built from real menu words (so the model has patterns to find)."""
import random

BASES = ["cà phê", "trà", "trà sữa", "sữa chua", "nước ép", "sinh tố", "matcha", "cacao"]
FLAVOURS = ["đào", "vải", "sen", "cam", "dâu", "xoài", "bơ", "dừa", "muối", "trứng", "sả", "ổi", "chanh dây",
            "việt quất", "khoai môn", "hạt dẻ", "gừng", "táo", "lựu", "mật ong"]
EXTRAS = ["", "", "", " đá", " nóng", " đá xay", " kem cheese", " trân châu", " ít đường", " thạch"]


def drink_names(n=400, seed=3):
    rng = random.Random(seed)
    out = set()
    while len(out) < n:
        name = rng.choice(BASES) + " " + rng.choice(FLAVOURS)
        if rng.random() < 0.25:
            name += " " + rng.choice(FLAVOURS)
        out.add(name + rng.choice(EXTRAS))
    return sorted(out)


def split(seed=3):
    """Given: 360 names to train on, 40 to measure on."""
    names = drink_names(seed=seed)
    random.Random(seed + 1).shuffle(names)
    return names[:360], names[360:]
