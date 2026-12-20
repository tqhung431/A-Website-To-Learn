"""Rule against learned classifier on 300 reviews it has never seen."""
from classify import accuracy, nb_classify, rule_classify, train_naive_bayes
from data import train_test

train, test = train_test()
model = train_naive_bayes([t for t, _ in train], [y for _, y in train])
labels = [y for _, y in test]
rule = [rule_classify(t) for t, _ in test]
learned = [nb_classify(t, model) for t, _ in test]
print(f"reviews: {len(train)} to learn from, {len(test)} to test on")
print(f"  hand-written rule  accuracy {accuracy(rule, labels):.1%}")
print(f"  naive Bayes        accuracy {accuracy(learned, labels):.1%}")
ranked = sorted(model["scores"].items(), key=lambda kv: (kv[1], kv[0]))
print("  most negative words:", ", ".join(f"{w} ({s:+.1f})" for w, s in ranked[:6]))
print("  most positive words:", ", ".join(f"{w} ({s:+.1f})" for w, s in ranked[::-1][:6]))
print("\nreviews the rule gets wrong and the learned model gets right:")
shown = 0
for (text, y), r, l in zip(test, rule, learned):
    if r != y and l == y and shown < 4:
        print(f"  [{y}] {text}")
        shown += 1
