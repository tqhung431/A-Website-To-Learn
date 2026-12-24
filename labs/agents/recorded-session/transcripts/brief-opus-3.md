# brief-opus-3

claude-opus-5-6, effort medium. Prompt: `prompts/brief.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Bash]
command: git log --oneline | head; git status --short; git ls-files; cat orders/*.py tests/*.py; cat README* CLAUDE.md 2>/dev/null
~~~~

~~~~text
[result]
Exit code 1
df6e3f2 start
orders/__init__.py
orders/store.py
orders/web.py
tests/__init__.py
tests/test_web.py
"""Orders, kept in memory."""
from dataclasses import dataclass


@dataclass
class Order:
    id: int
    customer: str
    status: str          # "paid", "shipped" or "cancelled"
    total: int           # dong


class Store:
    def __init__(self, orders=()):
        self.orders = list(orders)

    def all(self):
        return sorted(self.orders, key=lambda o: o.id)
"""The orders pages. handle() takes a request and returns (status, headers, body)."""
from html import escape


def handle(method, path, user, store):
    if user is None:
        return 401, {}, "log in first"
    if (method, path) == ("GET", "/orders"):
        return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store.all())
    return 404, {}, "not found"


def orders_page(orders):
    rows = "".join(f"<tr><td>{o.id}</td><td>{escape(o.customer)}</td><td>{o.total}</td></tr>" for o in orders)
    return f"<h1>Orders</h1><table>{rows}</table>"
import unittest

from orders.store import Order, Store
from orders.web import handle

STORE = Store([Order(1, "Lan", "paid", 450_000)])


class TestO
[... cut ...]
~~~~

~~~~text
[Bash]
command:
python3 - <<'E'
p='orders/web.py'; s=open(p).read()
s=s.replace('''from html import escape
''','''import csv
import io
from html import escape
''')
s=s.replace('''orders_page(store.all())
''','''orders_page(store.all())
    if (method, path) == ("GET", "/orders/export.csv"):
        headers = {
            "Content-Type": "text/csv; charset=utf-8",
            "Content-Disposition": 'attachment; filename="orders.csv"',
        }
        return 200, headers, orders_csv(store.all())
''')
s=s.replace('''return f"<h1>Orders</h1><table>{rows}</table>"
''','''return f'<h1>Orders</h1><p><a href="/orders/export.csv">Download CSV</a></p><table>{rows}</table>'


def orders_csv(orders):
    """All orders except cancelled ones, for Excel with Vietnamese regional settings."""
    out = io.StringIO()
    out.write("\\ufeff")  # without a BOM, Excel does not read the file as UTF-8
    writer = csv.writer(out, delimiter=";")
    writer.writerow(["id", "customer", "status", "total"])
    for o in orders:
        if o.status != "cancelled":
            writer.writerow([o.id, _as_text(o.customer), o.status, o.total])
    return out.getvalue()


def _as_text(value):
    """Customers type their own names: stop Excel from running one as a formula."""
    return "'" + value if value.lstrip().startswith(("=", "+", "-", "@")) else value
''')
open(p,'w').write(s)
p='tests/test_web.py'; s=open(p).read()
s=s.replace('import unittest\n','import csv\nimport io\nimport unittest\n',1).rstrip('\n')+'''

    def test_links_to_export(self):
        self.assertIn('href="/orders/export.csv"', handle("GET", "/orders", "an", STORE)[2])


class TestExport(unittest.TestCase):
    HEADER = ["id", "customer", "status", "total"]

    def export(self, *orders):
        status, headers, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertIn("attachment", headers["Content-Disposition"])
        return body

    def rows(self, *orders):
        body = self.export(*orders).removeprefix("\\ufeff")
        rows = list(csv.reader(io.StringIO(body, newline=""), delimiter=";"))
        self.assertEqual(rows[0], self.HEADER)
        return rows[1:]

    def test_login_needed(self):
        status, _, body = handle("GET", "/orders/export.csv", None, STORE)
        self.assertEqual(status, 401)
        self.assertNotIn("Lan", body)

    def test_leaves_out_cancelled_orders(self):
        rows = self.rows(
            Order(1, "Lan", "paid", 450_000),
            Order(2, "Minh", "cancelled", 100_000),
            Order(3, "Hoa", "shipped", 200_000),
        )
        self.assertEqual(rows, [["1", "Lan", "paid", "450000"], ["3", "Hoa", "shipped", "200000"]])

    def test_separator_in_name(self):
        body = self.export(Order(1, "Lan; Minh", "paid", 450_000))
        self.assertIn('\\r\\n1;"Lan; Minh";paid;450000\\r\\n', body)

    def test_quote_and_newline_in_name(self):
        name = 'Lan "Bé"\\nMinh'
        self.assertEqual(self.rows(Order(1, name, "paid", 1)), [["1", name, "paid", "1"]])

    def test_vietnamese_name(self):
        data = self.export(Order(1, "Nguyễn Thị Ánh Đào", "paid", 450_000)).encode("utf-8")
        self.assertTrue(data.startswith(b"\\xef\\xbb\\xbf"))  # Excel needs the BOM
        self.assertIn("Nguyễn Thị Ánh Đào", data.decode("utf-8-sig"))

    def test_no_orders(self):
        self.assertEqual(self.export(), "\\ufeffid;customer;status;total\\r\\n")

    def test_formula_in_name_stays_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(1)", " =1+1", "\\t=1+1"):
            with self.subTest(name=name):
                self.assertEqual(self.rows(Order(1, name, "paid", 1))[0][1], "'" + name)
'''
open(p,'w').write(s)
E
python3 -m unittest discover -s tests -t . -v 2>&1; echo "exit $?"; git status --short; git diff orders
~~~~

~~~~text
[result]
This Bash command contains multiple operations. The following parts require approval: python3 -, echo "exit $?"
~~~~

The inline script needs approval, so I'll use the file tools instead.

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
[Write]
file_path: /work/app/orders/web.py
content:
"""The orders pages. handle() takes a request and returns (status, headers, body)."""
import csv
import io
from html import escape


def handle(method, path, user, store):
    if user is None:
        return 401, {}, "log in first"
    if (method, path) == ("GET", "/orders"):
        return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store.all())
    if (method, path) == ("GET", "/orders/export.csv"):
        headers = {
            "Content-Type": "text/csv; charset=utf-8",
            "Content-Disposition": 'attachment; filename="orders.csv"',
        }
        return 200, headers, orders_csv(store.all())
    return 404, {}, "not found"


def orders_page(orders):
    rows = "".join(f"<tr><td>{o.id}</td><td>{escape(o.customer)}</td><td>{o.total}</td></tr>" for o in orders)
    return f'<h1>Orders</h1><p><a href="/orders/export.csv">Download CSV</a></p><table>{rows}</table>'


def orders_csv(orders):
    """All orders except cancelled ones, for Excel with Vietnamese regional settings."""
    out = io.StringIO()
    out.write("\ufeff")  # without a BOM, Excel does not read the file as UTF-8
    writer = csv.writer(out, delimiter=";")
    writer.writerow(["id", "customer", "status", "total"])
    for o in orders:
        if o.status != "cancelled":
            writer.writerow([o.id, _as_text(o.customer), o.status, o.total])
    return out.getvalue()


def _as_text(value):
    """Customers type their own names: stop Excel from running one as a formula."""
    return "'" + value if value.lstrip().startswith(("=", "+", "-", "@")) else value

~~~~

~~~~text
[result]
The file /work/app/orders/web.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Write]
file_path: /work/app/tests/test_web.py
content:
import csv
import io
import unittest

from orders.store import Order, Store
from orders.web import handle

STORE = Store([Order(1, "Lan", "paid", 450_000)])


class TestOrdersPage(unittest.TestCase):
    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders", None, STORE)[0], 401)

    def test_lists_orders(self):
        status, _, body = handle("GET", "/orders", "an", STORE)
        self.assertEqual(status, 200)
        self.assertIn("<td>Lan</td>", body)

    def test_links_to_export(self):
        self.assertIn('href="/orders/export.csv"', handle("GET", "/orders", "an", STORE)[2])


class TestExport(unittest.TestCase):
    def export(self, *orders):
        status, headers, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertIn("attachment", headers["Content-Disposition"])
        return body

    def rows(self, *orders):
        body = self.export(*orders).removeprefix("\ufeff")
        rows = list(csv.reader(io.StringIO(body, newline=""), delimiter=";"))
        self.assertEqual(rows[0], ["id", "customer", "status", "total"])
        return rows[1:]

    def test_login_needed(self):
        status, _, body = handle("GET", "/orders/export.csv", None, STORE)
        self.assertEqual(status, 401)
        self.assertNotIn("Lan", body)

    def test_leaves_out_cancelled_orders(self):
        rows = self.rows(
            Order(1, "Lan", "paid", 450_000),
            Order(2, "Minh", "cancelled", 100_000),
            Order(3, "Hoa", "shipped", 200_000),
        )
        self.assertEqual(rows, [["1", "Lan", "paid", "450000"], ["3", "Hoa", "shipped", "200000"]])

    def test_separator_in_name(self):
        body = self.export(Order(1, "Lan; Minh", "paid", 450_000))
        self.assertIn('\r\n1;"Lan; Minh";paid;450000\r\n', body)

    def test_quote_and_newline_in_name(self):
        name = 'Lan "Bé"\nMinh'
        self.assertEqual(self.rows(Order(1, name, "paid", 1)), [["1", name, "paid", "1"]])

    def test_vietnamese_name(self):
        data = self.export(Order(1, "Nguyễn Thị Ánh Đào", "paid", 450_000)).encode("utf-8")
        self.assertTrue(data.startswith(b"\xef\xbb\xbf"))  # Excel needs the BOM
        self.assertIn("Nguyễn Thị Ánh Đào", data.decode("utf-8-sig"))

    def test_no_orders(self):
        self.assertEqual(self.export(), "\ufeffid;customer;status;total\r\n")

    def test_formula_in_name_stays_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(1)", " =1+1", "\t=1+1"):
            with self.subTest(name=name):
                self.assertEqual(self.rows(Order(1, name, "paid", 1))[0][1], "'" + name)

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
..........
----------------------------------------------------------------------
Ran 10 tests in 0.001s

OK
~~~~

~~~~text
[Bash]
command: git status --short
~~~~

~~~~text
[result]
 M orders/web.py
 M tests/test_web.py
~~~~

The CSV export is in place at `GET /orders/export.csv`, with a "Download CSV" link on the orders page. All tests pass, but I haven't opened the file in Excel itself. Nothing is committed yet.

Output of the last run of `python3 -m unittest discover -s tests -t .`:

```
..........
----------------------------------------------------------------------
Ran 10 tests in 0.001s

OK
```

- **Export:** any logged-in user gets `orders.csv` with the columns `id;customer;status;total`, without cancelled orders. Anyone not logged in gets a 401.
- **Vietnamese names:** the file starts with a UTF-8 byte order mark (BOM), which Excel needs to show the accents correctly. Any other program reading this file should open it as "UTF-8 with BOM".
- **Totals:** these are plain whole numbers (`450000`), so Excel can add them up.
- **Names that look like formulas:** customers type their own names, so one like `=HYPERLINK(...)` could run as a formula on accounting's computer. Names starting with `=`, `+`, `-` or `@` (even after spaces) get a `'` in front, so accounting may see `'+84...` in such a cell.

The tests cover the five cases you listed. I also added tests for the page link, quotes and line breaks in a name, and formula-like names. The changes are only in `orders/web.py` and `tests/test_web.py`, with no new dependency.

`handle()` returns the body as text, as it did before, so the server code that calls it must send it as UTF-8. That code isn't in this repo, so I couldn't check it.
