# vague-sonnet-2

claude-sonnet-5-6, effort medium. Prompt: `prompts/vague.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Bash]
command: git status --short && git ls-files | head -100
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
[Bash]
command: cat orders/*.py tests/*.py; git log --oneline | head; ls -a
~~~~

~~~~text
[result]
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


class TestOrdersPage(unittest.TestCase):
    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders"
[... cut ...]
~~~~

~~~~text
[Bash]
command:
python3 - <<'E'
p='orders/web.py'; s=open(p).read()
s=s.replace('from html import escape\n','import csv\nimport io\nfrom html import escape\n')
s=s.replace('    return 404, {}','''    if (method, path) == ("GET", "/orders.csv"):
        headers = {
            "Content-Type": "text/csv; charset=utf-8",
            "Content-Disposition": 'attachment; filename="orders.csv"',
        }
        return 200, headers, orders_csv(store.all())
    return 404, {}''')
s=s.replace('return f"<h1>Orders</h1><table>','return f"<h1>Orders</h1><a href=\'/orders.csv\'>Download CSV</a><table>')
s+='''

def orders_csv(orders):
    out = io.StringIO()
    # The byte order mark tells Excel the file is UTF-8, so names like "Hùng" display correctly.
    out.write("\\ufeff")
    writer = csv.writer(out)
    writer.writerow(["Order ID", "Customer", "Status", "Total (VND)"])
    writer.writerows([o.id, excel_text(o.customer), o.status, o.total] for o in orders)
    return out.getvalue()


def excel_text(value):
    """Stop Excel from running user-entered text as a formula."""
    return "'" + value if value.startswith(("=", "+", "-", "@", "\\t", "\\r")) else value
'''
open(p,'w').write(s)
t='tests/test_web.py'; s=open(t).read()
s+='''

class TestOrdersCsv(unittest.TestCase):
    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders.csv", None, STORE)[0], 401)

    def test_exports_orders_for_excel(self):
        store = Store([
            Order(2, "=1+1", "cancelled", 0),
            Order(1, 'Hùng, "An" Co', "paid", 450_000),
        ])
        status, headers, body = handle("GET", "/orders.csv", "an", store)
        self.assertEqual(status, 200)
        self.assertIn("attachment", headers["Content-Disposition"])
        self.assertEqual(body, (
            "\\ufeffOrder ID,Customer,Status,Total (VND)\\r\\n"
            '1,"Hùng, ""An"" Co",paid,450000\\r\\n'
            "2,'=1+1,cancelled,0\\r\\n"
        ))
'''
open(t,'w').write(s)
E
python3 -m unittest 2>&1 | tail -5; git diff --stat
~~~~

~~~~text
[result]
This Bash command contains multiple operations. The following part requires approval: python3 - <<'E'
p='orders/web.py'; s=open(p).read()
s=s.replace('from html import escape\n','import csv\nimport io\nfrom html import escape\n')
s=s.replace('    return 404, {}','''    if (method, path) == ("GET", "/orders.csv"):
        headers = {
            "Content-Type": "text/csv; charset=utf-8",
            "Content-Disposition": 'attachment; filename="orders.csv"',
        }
        return 200, headers, orders_csv(store.all())
    return 404, {}''')
s=s.replace('return f"<h1>Orders</h1><table>','return f"<h1>Orders</h1><a href=\'/orders.csv\'>Download CSV</a><table>')
s+='''

def orders_csv(orders):
    out = io.StringIO()
    # The byte order mark tells Excel the file is UTF-8, so names like "Hùng" display correctly.
    out.write("\\ufeff")
    writer = csv.writer(out)
    writer.writerow(["Order ID", "Customer", "Status", "Total (VND)"])
    writer.writerows([o.id, excel_text(o.customer), o.status, o.total] for o in orders)
    return out.getvalue()


def excel_text(value):
    """Stop Excel from running user-entered text as a formula."""
    return "'" + value if value.startswith(("=",
[... cut ...]
~~~~

The scripted edit needs approval, so I'll make the changes with the file editing tools.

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
    return 404, {}, "not found"

new_string:
    if (method, path) == ("GET", "/orders.csv"):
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
    return f'<h1>Orders</h1><a href="/orders.csv">Download CSV</a><table>{rows}</table>'


def orders_csv(orders):
    out = io.StringIO()
    # The byte order mark tells Excel the file is UTF-8, so names like "Hùng" display correctly.
    out.write("\ufeff")
    writer = csv.writer(out)
    writer.writerow(["Order ID", "Customer", "Status", "Total (VND)"])
    writer.writerows([o.id, excel_text(o.customer), o.status, o.total] for o in orders)
    return out.getvalue()


def excel_text(value):
    """Stop Excel from running user-entered text as a formula."""
    return "'" + value if value.startswith(("=", "+", "-", "@", "\t", "\r")) else value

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
        self.assertIn("<td>Lan</td>", body)

new_string:
        self.assertIn("<td>Lan</td>", body)


class TestOrdersCsv(unittest.TestCase):
    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders.csv", None, STORE)[0], 401)

    def test_exports_orders_for_excel(self):
        store = Store([
            Order(2, "=1+1", "cancelled", 0),
            Order(1, 'Hùng, "An" Co', "paid", 450_000),
        ])
        status, headers, body = handle("GET", "/orders.csv", "an", store)
        self.assertEqual(status, 200)
        self.assertIn("attachment", headers["Content-Disposition"])
        self.assertEqual(body, (
            "\ufeffOrder ID,Customer,Status,Total (VND)\r\n"
            '1,"Hùng, ""An"" Co",paid,450000\r\n'
            "2,'=1+1,cancelled,0\r\n"
        ))

~~~~

~~~~text
[result]
The file /work/app/tests/test_web.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Bash]
command: python3 -m unittest
~~~~

~~~~text
[result]
....
----------------------------------------------------------------------
Ran 4 tests in 0.000s

OK
~~~~

I added the CSV export: there's now a **Download CSV** link on the orders page, served at `/orders.csv` with the same login requirement. All 4 tests pass, including the new ones. I haven't opened the file in Excel, and the changes aren't committed.

**What accounting gets**
- The columns are Order ID, Customer, Status and Total (VND), sorted by order ID.
- Totals are plain numbers, so they can be summed.
- Vietnamese names should display correctly, because the file is marked as UTF-8.
- A customer name starting with `=`, `+`, `-` or `@` gets a leading `'`, so Excel won't run it as a formula.

**Check with accounting**
- **Columns may not split:** the file uses commas. Excel on a computer with Vietnamese regional settings often expects semicolons, and then each row lands in a single column. Have them open one export; if that happens, it's a one-line change (`delimiter=";"` in `orders/web.py`).
- **Cancelled orders are included:** the Status column shows which they are, but summing the whole Total column would count them. If accounting only wants paid and shipped orders, I can filter out the cancelled ones.
