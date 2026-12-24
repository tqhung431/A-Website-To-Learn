# 1-interview

claude-opus-5-6, effort high. Prompt: `prompts/1-interview.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Bash]
command: git log --oneline | head -20; git status --short; git ls-files | head -100; wc -c $(git ls-files orders tests)
~~~~

~~~~text
[Glob]
pattern: **/*
~~~~

~~~~text
[result]
A nested command in this command can't be checked before it runs
~~~~

~~~~text
[result]
orders/__init__.py
orders/store.py
orders/web.py
tests/__init__.py
tests/test_web.py
.git/description
.git/hooks/pre-applypatch.sample
.git/hooks/pre-push.sample
.git/hooks/sendemail-validate.sample
.git/hooks/fsmonitor-watchman.sample
.git/hooks/commit-msg.sample
.git/hooks/post-update.sample
.git/hooks/update.sample
.git/hooks/pre-commit.sample
.git/hooks/pre-rebase.sample
.git/hooks/prepare-commit-msg.sample
.git/hooks/push-to-checkout.sample
.git/hooks/pre-merge-commit.sample
.git/hooks/pre-receive.sample
.git/hooks/applypatch-msg.sample
.git/info/exclude
.git/HEAD
.git/config
.git/objects/e6/9de29bb2d1d6434b8b29ae775ad8c2e48c5391
.git/objects/98/f049745edc6bce5f71c1cd4f46d217ce394b43
.git/objects/6a/8a27fddbeaf7cb3b7a4d60e32840d166a30442
.git/objects/78/68cb43af1347f50618cf69427e6364682ff124
.git/objects/71/125071d0776962f4dbffdfa4bcf6bc3cbb4862
.git/objects/59/7eb010e37dc8126154b2d98ae97c0b5f52d6cc
.git/objects/92/6164fd7242eb6cac0e81465956b97d30f9123b
.git/index
.git/objects/c1/f2be589a457f5e2848fec6d62445931baed8b9
.git/COMMIT_EDITMSG
.git/refs/heads/master
.git/logs/HEAD
.git/logs/refs/heads/master
~~~~

~~~~text
[Read]
file_path: /work/app/orders/store.py
~~~~

~~~~text
[result]
1	"""Orders, kept in memory."""
2	from dataclasses import dataclass
3	
4	
5	@dataclass
6	class Order:
7	    id: int
8	    customer: str
9	    status: str          # "paid", "shipped" or "cancelled"
10	    total: int           # dong
11	
12	
13	class Store:
14	    def __init__(self, orders=()):
15	        self.orders = list(orders)
16	
17	    def all(self):
18	        return sorted(self.orders, key=lambda o: o.id)
19	
~~~~

~~~~text
[Read]
file_path: /work/app/orders/web.py
~~~~

~~~~text
[result]
1	"""The orders pages. handle() takes a request and returns (status, headers, body)."""
2	from html import escape
3	
4	
5	def handle(method, path, user, store):
6	    if user is None:
7	        return 401, {}, "log in first"
8	    if (method, path) == ("GET", "/orders"):
9	        return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store.all())
10	    return 404, {}, "not found"
11	
12	
13	def orders_page(orders):
14	    rows = "".join(f"<tr><td>{o.id}</td><td>{escape(o.customer)}</td><td>{o.total}</td></tr>" for o in orders)
15	    return f"<h1>Orders</h1><table>{rows}</table>"
16	
~~~~

~~~~text
[Read]
file_path: /work/app/tests/test_web.py
~~~~

~~~~text
[result]
1	import unittest
2	
3	from orders.store import Order, Store
4	from orders.web import handle
5	
6	STORE = Store([Order(1, "Lan", "paid", 450_000)])
7	
8	
9	class TestOrdersPage(unittest.TestCase):
10	    def test_login_needed(self):
11	        self.assertEqual(handle("GET", "/orders", None, STORE)[0], 401)
12	
13	    def test_lists_orders(self):
14	        status, _, body = handle("GET", "/orders", "an", STORE)
15	        self.assertEqual(status, 200)
16	        self.assertIn("<td>Lan</td>", body)
17	
~~~~

~~~~text
[Bash]
command: wc -c orders/__init__.py tests/__init__.py
~~~~

~~~~text
[result]
0 orders/__init__.py
0 tests/__init__.py
0 total
~~~~

~~~~text
[Bash]
command: git log --stat
~~~~

~~~~text
[result]
commit c1f2be589a457f5e2848fec6d62445931baed8b9
Author: dev <dev@example.com>
Date:   Thu Dec 24 14:38:38 2026 +0000

    start

 orders/__init__.py |  0
 orders/store.py    | 18 ++++++++++++++++++
 orders/web.py      | 15 +++++++++++++++
 tests/__init__.py  |  0
 tests/test_web.py  | 16 ++++++++++++++++
 5 files changed, 49 insertions(+)
~~~~

~~~~text
[Bash]
command: python3 -c "import openpyxl; print(openpyxl.__version__)"
~~~~

~~~~text
[result]
This command requires approval
~~~~

I've read `orders/` and `tests/`, and haven't written anything. The app has one page, `GET /orders`, which shows id, customer and total for every order to anyone logged in.

**Questions, most important first**

1. **What will accounting do with the file?** For example, they might reconcile payments, report revenue or import it into accounting software. If it's an import, can you send me the required template or a sample file? That would settle most of the questions below.

2. **Do they need dates or a period, such as "November's orders"?** `Order` only has id, customer, status and total, so I can't filter by month or show a date. If they need this, where would the date come from, and which one matters: ordered, paid or shipped? This would make the job noticeably bigger.

3. **What should happen with cancelled orders?** The current page lists them alongside the others and doesn't show the status, so anyone summing the totals would overcount.
   - **a)** Include every order, with a status column (my suggestion).
   - **b)** Leave cancelled orders out.

4. **Who may download it?** The code only checks that someone is logged in and has no roles. Is any logged-in user fine, or only accounting? If only accounting, how do I recognise them?

5. **Is CSV that opens in Excel enough, or must it be a real `.xlsx`?**
   - **CSV:** needs no new dependency, and I'd encode it so Vietnamese names display correctly. It can't carry formatting or column widths, and Excel may ask some users to choose a separator, depending on their regional settings.
   - **`.xlsx`:** avoids those problems, but realistically means adding a library such as `openpyxl`. Are new dependencies OK?

6. **Which columns, and in what language?** I'd use order ID, customer, status and total (VND), with one row per order. Should the headers and status values be in Vietnamese or English? Is `total` before or after VAT, and does accounting need that labelled?

7. **Roughly how many orders are there?** The store is in memory, so I'd build the whole file in one go. That's fine for thousands of orders, but not for millions.

**What I'll do unless you object**
- Add an "Export to Excel" link on the orders page that downloads the file from a new URL. There would be no scheduled or emailed export.
- Sort by order ID, as the page does now.
- Write totals as plain numbers so Excel can sum them, with no totals row.
- Make sure customer names starting with `=`, `+`, `-` or `@` are treated as text, so Excel can't run them as formulas.
- Leave the existing page's columns as they are, and add tests for the login check, the file contents and Vietnamese names.

If you're short on time, answers to 1–5 are enough for me to start.
