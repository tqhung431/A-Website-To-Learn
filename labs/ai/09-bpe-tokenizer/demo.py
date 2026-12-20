"""Learn merges on the corpus and watch the token count fall."""
from bpe import END, encode, train
from corpus import TEXT

chars = len(TEXT.replace(" ", ""))
print(f"corpus: {len(TEXT.split())} words, {chars} characters (without spaces)\n")
print("  merges  vocabulary  tokens for the corpus")
base = set(TEXT.replace(" ", "")) | {END}
for n in (0, 25, 100, 200, 400):
    m = train(TEXT, n)
    print(f"  {len(m):6d}  {len(base) + len(m):10d}  {len(encode(TEXT, m)):9d}")
m = train(TEXT, 400)
print("\nfirst 12 merges:", ", ".join(a + "+" + b for a, b in m[:12]))
for s in ("cà phê sữa đá", "thanh toán thành công", "bánh mì phô mai", "Cà Phê"):
    print(f"  {s!r:26} -> {' | '.join(t.replace(END, '_') for t in encode(s, m))}")
