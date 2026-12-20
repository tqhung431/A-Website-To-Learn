# AI fundamentals labs (Python 3.11+ and numpy)

Starter code, tests and reference solutions for the **AI fundamentals** track: machine learning
from the ground up, for people who have never studied it. Each lab builds one idea by hand
(a classifier that learns by counting, gradient descent, linear and logistic regression, an
autograd engine, a neural network, a BPE tokenizer, embeddings, attention, decoding, an eval
harness, retrieval-augmented generation) and measures it on small, simulated data from the
Cà phê Mây coffee chain used in the Business analysis track.

Everything runs on a laptop CPU in seconds, with fixed seeds, and nothing calls a paid API.
The only dependency is numpy (`pip install numpy`, any version from 1.24).
The lessons themselves are on the website (in Vietnamese):
<https://tqhung431.github.io/A-Website-To-Learn/ai/>

| Folder | Lab | Topic |
| --- | --- | --- |
| `00-rules-vs-learning/` | 0.1 | Hand-written keyword rule against naive Bayes learned from labelled reviews |
| `01-numpy-basics/` | 0.2 | Broadcasting, pairwise distances, stable softmax, one-hot, mini-batches, k-NN |
| `02-gradient-descent/` | 1.1 | Cosine similarity, numerical gradients, gradient descent, learning rate, momentum |
| `03-linear-regression/` | 2.1 | Linear regression by gradient descent and by least squares, R², feature scaling |
| `04-overfitting/` | 2.2 | Polynomial features, train/validation split, validation curve, ridge |
| `05-logistic-regression/` | 3.1 | Stable sigmoid, binary cross-entropy, its gradient, L2, thresholds |
| `06-metrics/` | 3.2 | Confusion matrix, precision/recall/F1, threshold for a target recall, ROC AUC by ranks |
| `07-autograd/` | 4.1 | Scalar reverse-mode autodiff with a topological sort; a small network learns XOR |
| `08-mlp/` | 4.2 | Vectorised MLP: He init, ReLU, softmax cross-entropy, backprop, mini-batch SGD |
| `09-bpe-tokenizer/` | 5.1 | Byte-pair encoding: pair counts, merges, encoding by merge rank, decoding |
| `10-embeddings/` | 5.2 | TF-IDF search; co-occurrence, PPMI and SVD word embeddings; nearest neighbours |
| `11-bigram/` | 6.1 | Character bigram language model: counts, smoothing, NLL, perplexity, sampling |
| `12-attention/` | 6.2 | Scaled dot-product attention, causal mask, multi-head, positions, a transformer block |
| `13-sampling/` | 7.1 | Decoding: temperature, top-k, top-p, entropy, generation with a toy model |
| `14-eval-harness/` | 7.2 | Evals for an assistant: must/must-not checks, JSON, per-category scores, regressions |
| `15-rag/` | 8.1 | RAG: sentence chunks, BM25, recall@k, a cited prompt, extractive answers and refusals |

## Workflow

```
NN-name/
├── *.py               # starter code (raise NotImplementedError: fill in the TODOs) and given modules
├── tests/test_*.py    # the tests your code must pass (unittest)
├── solution/          # reference solution: only the files you edit
├── demo.py            # prints something worth looking at once your code works
└── Makefile
```

```bash
cd labs/ai/00-rules-vs-learning
make            # run the tests on YOUR code
make SOL=1      # the same tests against the reference solution
make demo       # the demo on your code (make demo SOL=1: on the solution)
```

`labs/ci.sh ai` checks that every solution passes and every untouched starter fails.
