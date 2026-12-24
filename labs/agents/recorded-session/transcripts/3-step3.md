# 3-step3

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
command: for f in orders/*.py tests/*.py; do echo "=== $f"; cat $f; done; python3 -m unittest discover -s tests -t . 2>&1
~~~~

~~~~text
[result]
A variable in this command can't be checked before it runs
~~~~

~~~~text
[Bash]
command: head -n 200 orders/*.py tests/*.py
~~~~

~~~~text
[result]
==> orders/__init__.py <==

==> orders/export.py <==
"""The CSV export for accounting."""
import csv
import io


def orders_csv(orders):
    out = io.StringIO()
    out.write("\ufeff")
    writer = csv.writer(out, delimiter=";", lineterminator="\r\n")
    writer.writerow(["id", "customer", "status", "total"])
    for order in orders:
        writer.writerow([order.id, order.customer, order.status, order.total])
    return out.getvalue()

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
        return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store
[... cut ...]
~~~~

~~~~text
[Bash]
command:
cat >> tests/test_export.py <<'EOF'

    def test_cancelled_left_out(self):
        orders = [
            Order(1, "Lan", "paid", 450000),
            Order(2, "Minh", "shipped", 120000),
            Order(3, "Hoa", "cancelled", 90000),
        ]
        self.assertEqual(
            orders_csv(orders),
            "\ufeffid;customer;status;total\r\n"
            "1;Lan;paid;450000\r\n"
            "2;Minh;shipped;120000\r\n",
        )
EOF
python3 -m unittest discover -s tests -t . 2>&1
~~~~

~~~~text
[result]
Exit code 1
F....
======================================================================
FAIL: test_cancelled_left_out (tests.test_export.TestOrdersCsv.test_cancelled_left_out)
----------------------------------------------------------------------
Traceback (most recent call last):
  File "/work/app/tests/test_export.py", line 33, in test_cancelled_left_out
    self.assertEqual(
    ~~~~~~~~~~~~~~~~^
        orders_csv(orders),
        ^^^^^^^^^^^^^^^^^^^
    ...<2 lines>...
        "2;Minh;shipped;120000\r\n",
        ^^^^^^^^^^^^^^^^^^^^^^^^^^^^
    )
    ^
AssertionError: '\ufe[39 chars]d;450000\r\n2;Minh;shipped;120000\r\n3;Hoa;cancelled;90000\r\n' != '\ufe[39 chars]d;450000\r\n2;Minh;shipped;120000\r\n'
  ﻿id;customer;status;total
  1;Lan;paid;450000
  2;Minh;shipped;120000
- 3;Hoa;cancelled;90000


----------------------------------------------------------------------
Ran 5 tests in 0.001s

FAILED (failures=1)
~~~~

The new test fails as expected, because the cancelled order is still in the output. Now the code:

~~~~text
[Bash]
command:
python3 - <<'EOF'
p='orders/export.py'
s=open(p,encoding='utf-8').read()
old="""    for order in orders:
        writer.writerow("""
new="""    for order in orders:
        if order.status == "cancelled":
            continue
        writer.writerow("""
assert s.count(old)==1
open(p,'w',encoding='utf-8').write(s.replace(old,new))
EOF
python3 -m unittest discover -s tests -t . 2>&1 && sed -i 's/^- \[ \] 3\./- [x] 3./' PLAN.md && git diff --stat && git diff PLAN.md orders
~~~~

~~~~text
[result]
This Bash command contains multiple operations. The following part requires approval: python3 -
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/orders/export.py
old_string:
    for order in orders:
        writer.writerow(
new_string:
    for order in orders:
        if order.status == "cancelled":
            continue
        writer.writerow(
~~~~

~~~~text
[result]
The file /work/app/orders/export.py has been updated successfully.

You may not have seen this part of the file. Its first lines and the lines around your edit:
1	"""The CSV export for accounting."""
2	import csv
3	import io
...
9	    writer = csv.writer(out, delimiter=";", lineterminator="\r\n")
10	    writer.writerow(["id", "customer", "status", "total"])
11	    for order in orders:
[your edit]
14	        writer.writerow([order.id, order.customer, order.status, order.total])
15	    return out.getvalue()
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t . 2>&1
~~~~

~~~~text
[result]
.....
----------------------------------------------------------------------
Ran 5 tests in 0.000s

OK
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/PLAN.md
old_string: - [ ] 3. Cancelled
new_string: - [x] 3. Cancelled
~~~~

~~~~text
[result]
The file /work/app/PLAN.md has been updated successfully.

You may not have seen this part of the file. Its first lines and the lines around your edit:
1	# Export orders for accounting
2	
3	## Goal
...
43	  - Test: `test_export.py`, `test_rows`: a paid and a shipped order give the expected lines in the order
44	    given, with `450000` as plain digits. A customer named `Nguyễn Ánh; "Hoa"` comes back unchanged when
45	    the result is read with `csv.reader(..., delimiter=";")`.
46	- [x] 3. Cancelled orders are left out.
47	  - Test: `test_export.py`, `test_cancelled_left_out`: of a paid, a shipped and a cancelled order, only
48	    the first two are in the result.
49	- [ ] 4. Customer names cannot run as formulas.
~~~~

Step 3 is done: cancelled orders are now left out of the CSV. I added `test_cancelled_left_out`, saw it fail because the cancelled row was still there, then added the filter in `orders/export.py`.

Output of `python3 -m unittest discover -s tests -t .`:

```
.....
----------------------------------------------------------------------
Ran 5 tests in 0.000s

OK
```

I ticked step 3 in `PLAN.md` and stopped there. The changes are not committed.
