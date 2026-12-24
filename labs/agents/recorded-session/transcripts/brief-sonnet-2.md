# brief-sonnet-2

claude-sonnet-5-6, effort medium. Prompt: `prompts/brief.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Bash]
command: git status --short && git ls-files && for f in $(git ls-files); do echo "=== $f"; cat "$f"; done
~~~~

~~~~text
[result]
A variable in this command can't be checked before it runs
~~~~

~~~~text
[Bash]
command: git status --short; git ls-files
~~~~

~~~~text
[result]
orders/__init__.py
orders/store.py
orders/web.py
tests/__init__.py
tests/test_web.py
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
python3 - <<'E'
p='orders/web.py'
s=open(p,encoding='utf-8').read()
s=s.replace('''from html import escape
''','''import csv
import io
from html import escape

# A cell starting with one of these can be run by Excel as a formula.
FORMULA_STARTS = ("=", "+", "-", "@", "\\t", "\\r", "\\n", "\\uff1d", "\\uff0b", "\\uff0d", "\\uff20")
''')
s=s.replace('''    return 404''','''    if (method, path) == ("GET", "/orders/export.csv"):
        headers = {
            "Content-Type": "text/csv; charset=utf-8",
            "Content-Disposition": 'attachment; filename="orders.csv"',
        }
        return 200, headers, orders_csv(store.all())
    return 404''')
s=s.replace('''    return f"<h1>Orders</h1><table>{rows}</table>"''','''    link = '<p><a href="/orders/export.csv">Download CSV</a></p>'
    return f"<h1>Orders</h1>{link}<table>{rows}</table>"


def orders_csv(orders):
    out = io.StringIO()
    out.write("\\ufeff")  # byte order mark, so Excel reads the file as UTF-8
    writer = csv.writer(out, delimiter=";")
    writer.writerow(["id", "customer", "status", "total"])
    for o in orders:
        if o.status != "cancelled":
            writer.writerow([o.id, as_text(o.customer), o.status, o.total])
    return out.getvalue()


def as_text(value):
    """Prefix an apostrophe to a value Excel could take for a formula."""
    return "'" + value if value.startswith(FORMULA_STARTS) else value''')
open(p,'w',encoding='utf-8').write(s)

p='tests/test_web.py'
s=open(p,encoding='utf-8').read()
s+='''

class TestExport(unittest.TestCase):
    HEADER = "\\ufeffid;customer;status;total\\r\\n"

    def export(self, *orders):
        status, _, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        return body

    def rows(self, *orders):
        text = self.export(*orders).removeprefix("\\ufeff")
        return list(csv.reader(io.StringIO(text, newline=""), delimiter=";"))[1:]

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders/export.csv", None, STORE)[0], 401)

    def test_download_headers(self):
        headers = handle("GET", "/orders/export.csv", "an", STORE)[1]
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')

    def test_cancelled_order_left_out(self):
        body = self.export(Order(1, "Lan", "paid", 450_000),
                           Order(2, "Minh", "cancelled", 90_000),
                           Order(3, "Hoa", "shipped", 120_000))
        self.assertEqual(body, self.HEADER + "1;Lan;paid;450000\\r\\n3;Hoa;shipped;120000\\r\\n")

    def test_separator_in_name(self):
        name = 'Lan; "Shop" Hoa'
        self.assertEqual(self.rows(Order(1, name, "paid", 1)), [["1", name, "paid", "1"]])

    def test_vietnamese_name(self):
        body = self.export(Order(1, "Nguyễn Thị Ánh Đào", "paid", 1))
        data = body.encode("utf-8")
        self.assertTrue(data.startswith(b"\\xef\\xbb\\xbf"))
        self.assertIn("Nguyễn Thị Ánh Đào", data.decode("utf-8-sig"))

    def test_formula_in_name_is_kept_as_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(A1)", "\\t=1", "\\r=1", "\\n=1", "\\uff1d1"):
            with self.subTest(name=name):
                self.assertEqual(self.rows(Order(1, name, "paid", 1))[0][1], "'" + name)

    def test_no_orders(self):
        self.assertEqual(self.export(), self.HEADER)

    def test_link_on_orders_page(self):
        body = handle("GET", "/orders", "an", STORE)[2]
        self.assertIn('href="/orders/export.csv"', body)
'''
s=s.replace('import unittest\n','import csv\nimport io\nimport unittest\n')
open(p,'w',encoding='utf-8').write(s)
E
python3 -m unittest discover -s tests -t . -v 2>&1; git status --short; git diff --stat
~~~~

~~~~text
[result]
This Bash command contains multiple operations. The following part requires approval: python3 -
~~~~

The script edit needs approval, so I'll make the changes with the file editing tools instead.

~~~~text
[Edit]
replace_all: False
file_path: /work/app/orders/web.py
old_string:
from html import escape

new_string:
import csv
import io
from html import escape

# A cell starting with one of these can be run by Excel as a formula.
FORMULA_STARTS = ("=", "+", "-", "@", "\t", "\r", "\n", "\uff1d", "\uff0b", "\uff0d", "\uff20")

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
    return 404, {}, "not found"

new_string:
    if (method, path) == ("GET", "/orders/export.csv"):
        headers = {
            "Content-Type": "text/csv; charset=utf-8",
            "Content-Disposition": 'attachment; filename="orders.csv"',
        }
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
    return f"<h1>Orders</h1><table>{rows}</table>"

new_string:
    link = '<p><a href="/orders/export.csv">Download CSV</a></p>'
    return f"<h1>Orders</h1>{link}<table>{rows}</table>"


def orders_csv(orders):
    out = io.StringIO()
    out.write("\ufeff")  # byte order mark, so Excel reads the file as UTF-8
    writer = csv.writer(out, delimiter=";")
    writer.writerow(["id", "customer", "status", "total"])
    for o in orders:
        if o.status != "cancelled":
            writer.writerow([o.id, as_text(o.customer), o.status, o.total])
    return out.getvalue()


def as_text(value):
    """Prefix an apostrophe to a value Excel could take for a formula."""
    return "'" + value if value.startswith(FORMULA_STARTS) else value

~~~~

~~~~text
[result]
The file /work/app/orders/web.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/tests/test_web.py
old_string:
import unittest

new_string:
import csv
import io
import unittest

~~~~

~~~~text
[result]
The file /work/app/tests/test_web.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/tests/test_web.py
old_string:
        self.assertIn("<td>Lan</td>", body)

new_string:
        self.assertIn("<td>Lan</td>", body)


class TestExport(unittest.TestCase):
    HEADER = "\ufeffid;customer;status;total\r\n"

    def export(self, *orders):
        status, _, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        return body

    def rows(self, *orders):
        text = self.export(*orders).removeprefix("\ufeff")
        return list(csv.reader(io.StringIO(text, newline=""), delimiter=";"))[1:]

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders/export.csv", None, STORE)[0], 401)

    def test_download_headers(self):
        headers = handle("GET", "/orders/export.csv", "an", STORE)[1]
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')

    def test_cancelled_order_left_out(self):
        body = self.export(Order(1, "Lan", "paid", 450_000),
                           Order(2, "Minh", "cancelled", 90_000),
                           Order(3, "Hoa", "shipped", 120_000))
        self.assertEqual(body, self.HEADER + "1;Lan;paid;450000\r\n3;Hoa;shipped;120000\r\n")

    def test_separator_in_name(self):
        name = 'Lan; "Shop" Hoa'
        self.assertEqual(self.rows(Order(1, name, "paid", 1)), [["1", name, "paid", "1"]])

    def test_vietnamese_name(self):
        data = self.export(Order(1, "Nguyễn Thị Ánh Đào", "paid", 1)).encode("utf-8")
        self.assertTrue(data.startswith(b"\xef\xbb\xbf"))
        self.assertIn("Nguyễn Thị Ánh Đào", data.decode("utf-8-sig"))

    def test_formula_in_name_is_kept_as_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(A1)", "\t=1", "\r=1", "\n=1", "\uff1d1"):
            with self.subTest(name=name):
                self.assertEqual(self.rows(Order(1, name, "paid", 1))[0][1], "'" + name)

    def test_no_orders(self):
        self.assertEqual(self.export(), self.HEADER)

    def test_link_on_orders_page(self):
        body = handle("GET", "/orders", "an", STORE)[2]
        self.assertIn('href="/orders/export.csv"', body)

~~~~

~~~~text
[result]
The file /work/app/tests/test_web.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t . -v
~~~~

~~~~text
[result]
test_cancelled_order_left_out (tests.test_web.TestExport.test_cancelled_order_left_out) ... ok
test_download_headers (tests.test_web.TestExport.test_download_headers) ... ok
test_formula_in_name_is_kept_as_text (tests.test_web.TestExport.test_formula_in_name_is_kept_as_text) ... ok
test_link_on_orders_page (tests.test_web.TestExport.test_link_on_orders_page) ... ok
test_login_needed (tests.test_web.TestExport.test_login_needed) ... ok
test_no_orders (tests.test_web.TestExport.test_no_orders) ... ok
test_separator_in_name (tests.test_web.TestExport.test_separator_in_name) ... ok
test_vietnamese_name (tests.test_web.TestExport.test_vietnamese_name) ... ok
test_lists_orders (tests.test_web.TestOrdersPage.test_lists_orders) ... ok
test_login_needed (tests.test_web.TestOrdersPage.test_login_needed) ... ok

----------------------------------------------------------------------
Ran 10 tests in 0.001s

OK
~~~~

The CSV export is in place at `GET /orders/export.csv`, with a "Download CSV" link on the orders page. All 10 tests pass. Output of the last run (`python3 -m unittest discover -s tests -t . -v`):

```
test_cancelled_order_left_out (tests.test_web.TestExport.test_cancelled_order_left_out) ... ok
test_download_headers (tests.test_web.TestExport.test_download_headers) ... ok
test_formula_in_name_is_kept_as_text (tests.test_web.TestExport.test_formula_in_name_is_kept_as_text) ... ok
test_link_on_orders_page (tests.test_web.TestExport.test_link_on_orders_page) ... ok
test_login_needed (tests.test_web.TestExport.test_login_needed) ... ok
test_no_orders (tests.test_web.TestExport.test_no_orders) ... ok
test_separator_in_name (tests.test_web.TestExport.test_separator_in_name) ... ok
test_vietnamese_name (tests.test_web.TestExport.test_vietnamese_name) ... ok
test_lists_orders (tests.test_web.TestOrdersPage.test_lists_orders) ... ok
test_login_needed (tests.test_web.TestOrdersPage.test_login_needed) ... ok

----------------------------------------------------------------------
Ran 10 tests in 0.001s

OK
```

I changed only `orders/web.py` and `tests/test_web.py`, added no dependency, and committed nothing.

Two things I added for Excel:

- **Vietnamese names:** the file starts with a UTF-8 byte order mark, so Excel reads the accents correctly.
- **Formulas in names:** customers type their own names, so one like `=1+1` could run as a formula when accounting opens the file. Names starting with `=`, `+`, `-`, `@`, a tab or a line break (including the full-width forms of those symbols) get a leading `'`. The catch is that the apostrophe is part of the exported name and may show in the cell.

Not checked:

- **Real Excel:** I haven't opened the file in Excel with Vietnamese settings. Download it once and check that there are four columns and the accents look right.
- **Web server:** `handle()` returns text, and the repo has no server code. The server that calls it needs to send that text as UTF-8.
