"""Ask the assistant, look at one prompt, then evaluate retrieval and answers."""
from docs import DOCS, QUESTIONS
from rag import Index, answer, build_prompt, evaluate, recall_at_k, retrieve

index = Index(DOCS)
print(f"{len(DOCS)} documents, {len(index.chunks)} chunks of at most 40 words\n")
for q in ("Món đặt trước được giữ ở kệ bao lâu?", "Điểm Mây có hạn bao lâu?", "Wifi của quán mật khẩu là gì?"):
    text, doc = answer(q, index)
    print(f"Q: {q}\nA: {text}" + (f"   (nguồn: {doc})" if doc else "") + "\n")
q = "Thanh toán lỗi nhưng bị trừ tiền thì bao lâu được hoàn?"
print("prompt for an LLM:\n" + "-" * 60)
print(build_prompt(q, index, retrieve(q, index, 2)))
print("-" * 60)
print("\nretrieval:  " + "   ".join(f"recall@{k} {recall_at_k(QUESTIONS, index, k):.0%}" for k in (1, 2, 3, 5)))
for cov in (0.3, 0.5, 0.7, 0.9):
    r = evaluate(QUESTIONS, index, 3, cov)
    print(f"min_coverage {cov}: answered {r['answered']:.0%} of 16, refused {r['refused']:.0%} of 4")
r = evaluate(QUESTIONS, index)
for q, text in r["wrong"]:
    print(f"  wrong: {q} -> {text}")
