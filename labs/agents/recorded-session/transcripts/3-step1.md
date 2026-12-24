# 3-step1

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
command: head -n 100 orders/*.py tests/*.py; python3 -m unittest discover -s tests -t . 2>&1
~~~~

~~~~text
[result]
==> orders/__init__.py <==

==> orders/store.py <==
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

==> orders/web.py <==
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

==> tests/__init__.py <==

==> tests/test_web.py <==
import unittest

from orders.store import Order, Store
from orders.web import handle

STORE = Store([Order(1, "Lan", "paid", 450_00
[... cut ...]
~~~~

Step 1 only: the test comes first.

~~~~text
[Bash]
command:
cat > tests/test_export.py <<'EOF'
import unittest

from orders.export import orders_csv


class TestOrdersCsv(unittest.TestCase):
    def test_header(self):
        self.assertEqual(orders_csv([]), "\ufeffid;customer;status;total\r\n")
EOF
python3 -m unittest discover -s tests -t . 2>&1
~~~~

~~~~text
[result]
Exit code 1
E..
======================================================================
ERROR: tests.test_export (unittest.loader._FailedTest.tests.test_export)
----------------------------------------------------------------------
ImportError: Failed to import test module: tests.test_export
Traceback (most recent call last):
  File "/usr/local/lib/python3.13/unittest/loader.py", line 403, in _find_test_path
    module = self._get_module_from_name(name)
  File "/usr/local/lib/python3.13/unittest/loader.py", line 346, in _get_module_from_name
    __import__(name)
    ~~~~~~~~~~^^^^^^
  File "/work/app/tests/test_export.py", line 3, in <module>
    from orders.export import orders_csv
ModuleNotFoundError: No module named 'orders.export'


----------------------------------------------------------------------
Ran 3 tests in 0.000s

FAILED (errors=1)
~~~~

It fails because `orders/export.py` doesn't exist yet. Next, the smallest code that passes; the `csv` module belongs to step 2.

~~~~text
[Bash]
command:
cat > orders/export.py <<'EOF'
"""The CSV export for accounting."""


def orders_csv(orders):
    return "\ufeffid;customer;status;total\r\n"
EOF
python3 -m unittest discover -s tests -t . 2>&1 && sed -i 's/^- \[ \] 1\. /- [x] 1. /' PLAN.md && git diff PLAN.md && git status --short
~~~~

~~~~text
[result]
...
----------------------------------------------------------------------
Ran 3 tests in 0.000s

OK
diff --git a/PLAN.md b/PLAN.md
index 0983c63..5a319da 100644
--- a/PLAN.md
+++ b/PLAN.md
@@ -37,7 +37,7 @@ test passes.
 
 ## Steps
 
-- [ ] 1. `orders_csv([])` returns the BOM and the header line.
+- [x] 1. `orders_csv([])` returns the BOM and the header line.
   - Test: `test_export.py`, `test_header`: the result is exactly `"\ufeffid;customer;status;total\r\n"`.
 - [ ] 2. One line per order, written with the standard `csv` module.
   - Test: `test_export.py`, `test_rows`: a paid and a shipped order give the expected lines in the order
 M PLAN.md
?? orders/export.py
?? tests/test_export.py
~~~~

Step 1 is done and ticked in `PLAN.md`. The check passes:

```
$ python3 -m unittest discover -s tests -t .
...
----------------------------------------------------------------------
Ran 3 tests in 0.000s

OK
```

- **Test first:** I added `test_header` in `tests/test_export.py` and saw it fail with `ModuleNotFoundError: No module named 'orders.export'`.
- **Code:** `orders_csv(orders)` in the new `orders/export.py` returns only the BOM and header line. It ignores `orders` until step 2.

I stopped here as you asked and haven't committed anything.
