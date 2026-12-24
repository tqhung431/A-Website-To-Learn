# brief-sonnet-1

claude-sonnet-5-6, effort medium. Prompt: `prompts/brief.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Bash]
command: git status --short && git log --oneline | head -5 && git ls-files && for f in $(git ls-files | grep -v '\.png$'); do echo "=== $f"; cat "$f"; done
~~~~

~~~~text
[result]
A variable in this command can't be checked before it runs
~~~~

~~~~text
[Bash]
command: git status --short; git log --oneline | head -5; git ls-files
~~~~

~~~~text
[result]
c1f2be5 start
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
python3 - <<'EOF'
p='orders/web.py'
s=open(p,encoding='utf-8').read()
s=s.replace('''from html import escape
''','''import csv
import io
from html import escape
''')
s=s.replace('''        return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store.all())
''','''        return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store.all())
    if (method, path) == ("GET", "/orders/export.csv"):
        headers = {
            "Content-Type": "text/csv; charset=utf-8",
            "Content-Disposition": 'attachment; filename="orders.csv"',
        }
        return 200, headers, orders_csv(store.all())
''')
s=s.replace('''    return f"<h1>Orders</h1><table>{rows}</table>"
''','''    return f'<h1>Orders</h1><p><a href="/orders/export.csv">Download CSV</a></p><table>{rows}</table>'


def orders_csv(orders):
    out = io.StringIO()
    # The byte order mark makes Excel read the file as UTF-8, so Vietnamese names display correctly.
    out.write("\\ufeff")
    writer = csv.writer(out, delimiter=";")
    writer.writerow(["id", "customer", "status", "total"])
    writer.writerows([o.id, as_text(o.customer), o.status, o.total] for o in orders if o.status != "cancelled")
    return out.getvalue()


def as_text(value):
    """Stop Excel from running customer-typed text as a formula."""
    return "'" + value if value.startswith(("=", "+", "-", "@", "\\t", "\\r", "\\n")) else value
''')
open(p,'w',encoding='utf-8').write(s)

p='tests/test_web.py'
s=open(p,encoding='utf-8').read()
s=s.replace('''import unittest
''','''import csv
import io
import unittest
''')
s+='''

class TestOrdersExport(unittest.TestCase):
    HEADER = ["id", "customer", "status", "total"]

    def export(self, *orders):
        status, _, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        # Encode and decode as the download would be: the BOM must lead the bytes.
        data = body.encode("utf-8")
        self.assertTrue(data.startswith(b"\\xef\\xbb\\xbf"))
        return list(csv.reader(io.StringIO(data.decode("utf-8-sig"), newline=""), delimiter=";"))

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders/export.csv", None, STORE)[0], 401)

    def test_download_headers(self):
        headers = handle("GET", "/orders/export.csv", "an", STORE)[1]
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')

    def test_leaves_out_cancelled_orders(self):
        rows = self.export(
            Order(1, "Lan", "paid", 450_000),
            Order(2, "Minh", "cancelled", 90_000),
            Order(3, "Hoa", "shipped", 120_000),
        )
        self.assertEqual(rows, [self.HEADER, ["1", "Lan", "paid", "450000"], ["3", "Hoa", "shipped", "120000"]])

    def test_semicolon_in_name_stays_in_one_column(self):
        rows = self.export(Order(1, 'Lan; "Shop" Hoa', "paid", 1))
        self.assertEqual(rows[1], ["1", 'Lan; "Shop" Hoa', "paid", "1"])

    def test_vietnamese_name(self):
        rows = self.export(Order(1, "Nguyễn Thị Đượm", "paid", 1))
        self.assertEqual(rows[1][1], "Nguyễn Thị Đượm")

    def test_formula_in_name_is_kept_as_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(A1)", "\\t=1", "\\r=1", "\\n=1"):
            with self.subTest(name=name):
                self.assertEqual(self.export(Order(1, name, "paid", 1))[1][1], "'" + name)

    def test_no_orders_gives_header_only(self):
        self.assertEqual(self.export(), [self.HEADER])

    def test_orders_page_links_to_export(self):
        body = handle("GET", "/orders", "an", STORE)[2]
        self.assertIn('href="/orders/export.csv"', body)
'''
open(p,'w',encoding='utf-8').write(s)
EOF
python3 -m unittest discover -s tests -t . -v 2>&1; git status --short; git diff --stat
~~~~

~~~~text
[result]
This Bash command contains multiple operations. The following part requires approval: python3 -
~~~~

The inline script needs approval, so I'll make the changes with the file edit tools.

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
orders_page(store.all())
    return 404
new_string:
orders_page(store.all())
    if (method, path) == ("GET", "/orders/export.csv"):
        headers = {
            "Content-Type": "text/csv; charset=utf-8",
            "Content-Disposition": 'attachment; filename="orders.csv"',
        }
        return 200, headers, orders_csv(store.all())
    return 404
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
    return f'<h1>Orders</h1><p><a href="/orders/export.csv">Download CSV</a></p><table>{rows}</table>'


def orders_csv(orders):
    out = io.StringIO()
    # The byte order mark makes Excel read the file as UTF-8, so Vietnamese names display correctly.
    out.write("\ufeff")
    writer = csv.writer(out, delimiter=";")
    writer.writerow(["id", "customer", "status", "total"])
    writer.writerows([o.id, as_text(o.customer), o.status, o.total] for o in orders if o.status != "cancelled")
    return out.getvalue()


def as_text(value):
    """Stop Excel from running customer-typed text as a formula."""
    return "'" + value if value.startswith(("=", "+", "-", "@", "\t", "\r", "\n")) else value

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

    def test_links_to_export(self):
        body = handle("GET", "/orders", "an", STORE)[2]
        self.assertIn('href="/orders/export.csv"', body)


class TestOrdersExport(unittest.TestCase):
    HEADER = ["id", "customer", "status", "total"]

    def export(self, *orders):
        status, _, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        # Encode and decode as the download would be: the BOM must lead the bytes.
        data = body.encode("utf-8")
        self.assertTrue(data.startswith(b"\xef\xbb\xbf"))
        return list(csv.reader(io.StringIO(data.decode("utf-8-sig"), newline=""), delimiter=";"))

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders/export.csv", None, STORE)[0], 401)

    def test_download_headers(self):
        headers = handle("GET", "/orders/export.csv", "an", STORE)[1]
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')

    def test_leaves_out_cancelled_orders(self):
        rows = self.export(
            Order(1, "Lan", "paid", 450_000),
            Order(2, "Minh", "cancelled", 90_000),
            Order(3, "Hoa", "shipped", 120_000),
        )
        self.assertEqual(rows, [self.HEADER, ["1", "Lan", "paid", "450000"], ["3", "Hoa", "shipped", "120000"]])

    def test_semicolon_in_name_stays_in_one_column(self):
        rows = self.export(Order(1, 'Lan; "Shop" Hoa', "paid", 1))
        self.assertEqual(rows[1], ["1", 'Lan; "Shop" Hoa', "paid", "1"])

    def test_vietnamese_name(self):
        rows = self.export(Order(1, "Nguyễn Thị Đượm", "paid", 1))
        self.assertEqual(rows[1][1], "Nguyễn Thị Đượm")

    def test_formula_in_name_is_kept_as_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(A1)", "\t=1", "\r=1", "\n=1"):
            with self.subTest(name=name):
                self.assertEqual(self.export(Order(1, name, "paid", 1))[1][1], "'" + name)

    def test_no_orders_gives_header_only(self):
        self.assertEqual(self.export(), [self.HEADER])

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

`GET /orders/export.csv` now works for any logged-in user, and the orders page links to it. It returns every order except cancelled ones, with columns `id;customer;status;total`. The changes are in `orders/web.py` and `tests/test_web.py`, uncommitted, with no new dependency.

Output of the last run of `python3 -m unittest discover -s tests -t .`:

```
..........
----------------------------------------------------------------------
Ran 10 tests in 0.001s

OK
```

The tests cover login, a cancelled order, `;` in a name, a Vietnamese name and the header-only file. They also cover the download headers, formula-like names and the page link.

Two things I added for Excel:
- **Vietnamese names:** the file starts with a UTF-8 byte order mark, so Excel reads names like `Nguyễn Thị Đượm` correctly.
- **Formulas typed as names:** customers type their own names, so one starting with `=`, `+`, `-` or `@` (or a tab or line break) could run as a formula when accounting opens the file. Those names get a leading `'`, which will probably show in the cell. Other names are unchanged.

I haven't opened the file in Excel itself; the tests only read it back with Python's `csv` module. The repo also has no server code, so check that whatever calls `handle()` sends the body as UTF-8. A quick download and open on an accounting machine would confirm both.
