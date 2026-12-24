# 3-step5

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
orders/web.py
tests/__init__.py
tests/test_web.py
tests/test_export.py
orders/export.py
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
command:
cat >> tests/test_web.py <<'EOF'


class TestCsvDownload(unittest.TestCase):
    def test_csv_download(self):
        store = Store([Order(2, "Minh", "shipped", 120_000), Order(1, "Lan", "paid", 450_000)])
        status, headers, body = handle("GET", "/orders.csv", "an", store)
        self.assertEqual(status, 200)
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')
        self.assertEqual(body, "\ufeffid;customer;status;total\r\n1;Lan;paid;450000\r\n2;Minh;shipped;120000\r\n")
        self.assertEqual(handle("GET", "/orders.csv", None, store)[0], 401)
EOF
python3 -m unittest discover -s tests -t .
~~~~

~~~~text
[result]
Exit code 1
....F..
======================================================================
FAIL: test_csv_download (tests.test_web.TestCsvDownload.test_csv_download)
----------------------------------------------------------------------
Traceback (most recent call last):
  File "/work/app/tests/test_web.py", line 23, in test_csv_download
    self.assertEqual(status, 200)
    ~~~~~~~~~~~~~~~~^^^^^^^^^^^^^
AssertionError: 404 != 200

----------------------------------------------------------------------
Ran 7 tests in 0.001s

FAILED (failures=1)
~~~~

The new test fails as expected (404, because the route doesn't exist yet), so I'm adding the route now.

~~~~text
[Bash]
command:
python3 - <<'EOF'
p='orders/web.py'
s=open(p).read()
s=s.replace('from html import escape\n','from html import escape\n\nfrom orders.export import orders_csv\n')
s=s.replace('    return 404,','''    if (method, path) == ("GET", "/orders.csv"):
        headers = {"Content-Type": "text/csv; charset=utf-8",
                   "Content-Disposition": 'attachment; filename="orders.csv"'}
        return 200, headers, orders_csv(store.all())
    return 404,''')
open(p,'w').write(s)
EOF
python3 -m unittest discover -s tests -t . && sed -i 's/^- \[ \] 5\./- [x] 5./' PLAN.md; git diff --stat; git diff PLAN.md orders
~~~~

~~~~text
[result]
This Bash command contains multiple operations. The following part requires approval: python3 -
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/orders/web.py
old_string:     return 404, {}, "not found"
new_string:
    if (method, path) == ("GET", "/orders.csv"):
        headers = {"Content-Type": "text/csv; charset=utf-8",
                   "Content-Disposition": 'attachment; filename="orders.csv"'}
        return 200, headers, orders_csv(store.all())
    return 404, {}, "not found"
~~~~

~~~~text
[result]
The file /work/app/orders/web.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/orders/web.py
old_string:
from html import escape

new_string:
from html import escape

from orders.export import orders_csv

~~~~

~~~~text
[result]
The file /work/app/orders/web.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t .
~~~~

~~~~text
[result]
.......
----------------------------------------------------------------------
Ran 7 tests in 0.000s

OK
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/PLAN.md
old_string: - [ ] 5.
new_string: - [x] 5.
~~~~

~~~~text
[result]
The file /work/app/PLAN.md has been updated successfully.

You may not have seen this part of the file. Its first lines and the lines around your edit:
1	# Export orders for accounting
2	
3	## Goal
...
49	- [x] 4. Customer names cannot run as formulas.
50	  - Test: `test_export.py`, `test_formula_names`: for each of the six starting characters, the name comes
51	    back with a leading `'`; `Lan` is unchanged.
52	- [x] 5. `GET /orders.csv` serves the file.
53	  - Test: `test_web.py`, `test_csv_download`: a logged-in user gets 200, `Content-Type: text/csv; charset=utf-8`,
54	    `Content-Disposition: attachment; filename="orders.csv"`, and the orders sorted by id even when the
55	    store holds them unsorted. Without a user the answer is 401.
~~~~

Step 5 is done: `GET /orders.csv` now serves the file, and I ticked the step in `PLAN.md`.

I wrote `test_csv_download` first and saw it fail with `404 != 200`. After adding the route in `orders/web.py`, the check passes:

```
$ python3 -m unittest discover -s tests -t .
.......
----------------------------------------------------------------------
Ran 7 tests in 0.000s

OK
```

I stopped here, so step 6 (the "Export to Excel" link) is still open. I haven't committed anything.
