# 3-step6

claude-sonnet-5-6, effort medium. Prompt: `prompts/3-step.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Bash]
command: cat PLAN.md; git status --short; git log --oneline | head; ls -la
~~~~

~~~~text
[result]
# Export orders for accounting

## Goal

Once a week, accounting downloads all orders that are not cancelled as a CSV file, opens it in Excel
(Vietnamese regional settings) and checks payments by hand.

`GET /orders.csv`, for any logged-in user, returns a file like this:

```
id;customer;status;total
1;Lan;paid;450000
```

- Separator `;`, lines ending in CRLF, UTF-8 with a BOM so Excel shows Vietnamese names correctly.
- Orders sorted by id. Totals are plain digits, in dong, so Excel can sum them.
- Customer names starting with `=`, `+`, `-`, `@`, tab or carriage return get a leading `'`, so Excel
  does not run them as formulas. The `'` is visible in the cell.

## Scope

Touch only `orders/` and `tests/`, apart from ticking the steps in this file.

- New: `orders/export.py` with `orders_csv(orders)`, which returns the file as a string; `tests/test_export.py`.
- Changed: `orders/web.py` (route and link), `tests/test_web.py`.
- Not included: dates or period filters, VAT, a totals row, `.xlsx`, roles, new dependencies, changes to
  `Order` or to the columns of the orders page.

## Check

```
python3 -m unittest discover -s tests -t .
```

For each step: write the test, see it fail, 
[... cut ...]
~~~~

~~~~text
[Bash]
command: for f in orders/*.py tests/*.py; do echo "=== $f"; cat $f; done
~~~~

~~~~text
[result]
A variable in this command can't be checked before it runs
~~~~

~~~~text
[Glob]
pattern: {orders,tests}/**/*.py
~~~~

~~~~text
[result]
orders/__init__.py
orders/store.py
tests/__init__.py
tests/test_export.py
orders/export.py
tests/test_web.py
orders/web.py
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
4	from orders.export import orders_csv
5	
6	
7	def handle(method, path, user, store):
8	    if user is None:
9	        return 401, {}, "log in first"
10	    if (method, path) == ("GET", "/orders"):
11	        return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store.all())
12	    if (method, path) == ("GET", "/orders.csv"):
13	        headers = {"Content-Type": "text/csv; charset=utf-8",
14	                   "Content-Disposition": 'attachment; filename="orders.csv"'}
15	        return 200, headers, orders_csv(store.all())
16	    return 404, {}, "not found"
17	
18	
19	def orders_page(orders):
20	    rows = "".join(f"<tr><td>{o.id}</td><td>{escape(o.customer)}</td><td>{o.total}</td></tr>" for o in orders)
21	    return f"<h1>Orders</h1><table>{rows}</table>"
22	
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
18	
19	class TestCsvDownload(unittest.TestCase):
20	    def test_csv_download(self):
21	        store = Store([Order(2, "Minh", "shipped", 120_000), Order(1, "Lan", "paid", 450_000)])
22	        status, headers, body = handle("GET", "/orders.csv", "an", store)
23	        self.assertEqual(status, 200)
24	        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
25	        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')
26	        self.assertEqual(body, "\ufeffid;customer;status;total\r\n1;Lan;paid;450000\r\n2;Minh;shipped;120000\r\n")
27	        self.assertEqual(handle("GET", "/orders.csv", None, store)[0], 401)
28	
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
file_path: /work/app/orders/export.py
~~~~

~~~~text
[result]
1	"""The CSV export for accounting."""
2	import csv
3	import io
4	
5	FORMULA_STARTS = ("=", "+", "-", "@", "\t", "\r")
6	
7	
8	def orders_csv(orders):
9	    out = io.StringIO()
10	    out.write("\ufeff")
11	    writer = csv.writer(out, delimiter=";", lineterminator="\r\n")
12	    writer.writerow(["id", "customer", "status", "total"])
13	    for order in orders:
14	        if order.status == "cancelled":
15	            continue
16	        customer = order.customer
17	        if customer.startswith(FORMULA_STARTS):
18	            customer = "'" + customer
19	        writer.writerow([order.id, customer,order.status, order.total])
20	    return out.getvalue()
21	
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/tests/test_web.py
old_string:
        self.assertIn("<td>Lan</td>", body)

new_string:
        self.assertIn("<td>Lan</td>", body)

    def test_export_link(self):
        body = handle("GET", "/orders", "an", STORE)[2]
        self.assertIn('<a href="/orders.csv">Export to Excel</a>', body)

~~~~

~~~~text
[result]
The file /work/app/tests/test_web.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t .
~~~~

~~~~text
[result]
Exit code 1
.....F..
======================================================================
FAIL: test_export_link (tests.test_web.TestOrdersPage.test_export_link)
----------------------------------------------------------------------
Traceback (most recent call last):
  File "/work/app/tests/test_web.py", line 20, in test_export_link
    self.assertIn('<a href="/orders.csv">Export to Excel</a>', body)
    ~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
AssertionError: '<a href="/orders.csv">Export to Excel</a>' not found in '<h1>Orders</h1><table><tr><td>1</td><td>Lan</td><td>450000</td></tr></table>'

----------------------------------------------------------------------
Ran 8 tests in 0.001s

FAILED (failures=1)
~~~~

The new test fails as expected because the link isn't there yet, so I'm adding it now.

~~~~text
[Edit]
replace_all: False
file_path: /work/app/orders/web.py
old_string:     return f"<h1>Orders</h1><table>{rows}</table>"
new_string:     return f'<h1>Orders</h1><a href="/orders.csv">Export to Excel</a><table>{rows}</table>'
~~~~

~~~~text
[result]
The file /work/app/orders/web.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t . -v 2>&1
~~~~

~~~~text
[result]
test_cancelled_left_out (tests.test_export.TestOrdersCsv.test_cancelled_left_out) ... ok
test_formula_names (tests.test_export.TestOrdersCsv.test_formula_names) ... ok
test_header (tests.test_export.TestOrdersCsv.test_header) ... ok
test_rows (tests.test_export.TestOrdersCsv.test_rows) ... ok
test_csv_download (tests.test_web.TestCsvDownload.test_csv_download) ... ok
test_export_link (tests.test_web.TestOrdersPage.test_export_link) ... ok
test_lists_orders (tests.test_web.TestOrdersPage.test_lists_orders) ... ok
test_login_needed (tests.test_web.TestOrdersPage.test_login_needed) ... ok

----------------------------------------------------------------------
Ran 8 tests in 0.001s

OK
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t . 2>&1
~~~~

~~~~text
[result]
........
----------------------------------------------------------------------
Ran 8 tests in 0.000s

OK
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/PLAN.md
old_string: - [ ] 6.
new_string: - [x] 6.
~~~~

~~~~text
[result]
The file /work/app/PLAN.md has been updated successfully.

You may not have seen this part of the file. Its first lines and the lines around your edit:
1	# Export orders for accounting
2	
3	## Goal
...
53	  - Test: `test_web.py`, `test_csv_download`: a logged-in user gets 200, `Content-Type: text/csv; charset=utf-8`,
54	    `Content-Disposition: attachment; filename="orders.csv"`, and the orders sorted by id even when the
55	    store holds them unsorted. Without a user the answer is 401.
56	- [x] 6. The orders page has an "Export to Excel" link to `/orders.csv`.
57	  - Test: `test_web.py`, `test_export_link`: the page contains `<a href="/orders.csv">Export to Excel</a>`.
58	
59	## After the steps
~~~~

Step 6 is done: the orders page now has an "Export to Excel" link to `/orders.csv`, placed between the heading and the table (`orders/web.py`).

I wrote `test_export_link` first, and it failed because the link was missing. After the change, `python3 -m unittest discover -s tests -t .` gives:

```
........
----------------------------------------------------------------------
Ran 8 tests in 0.000s

OK
```

I ticked step 6 in `PLAN.md` and stopped there. I haven't committed; the earlier steps each have their own commit, so I can add a `step 6` one if you like.

All the steps are now ticked, but the plan has one check left before you announce the export. Someone in accounting needs to open a downloaded file in Excel and confirm that there are four columns, Vietnamese names are readable and the totals can be summed. The tests can't check that.
