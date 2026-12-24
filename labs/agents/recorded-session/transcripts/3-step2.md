# 3-step2

claude-sonnet-5-6, effort medium. Prompt: `prompts/3-step.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Bash]
command: cat PLAN.md; git status --short; git log --oneline | head; ls -a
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
file_path: /work/app/orders/export.py
~~~~

~~~~text
[result]
1	"""The CSV export for accounting."""
2	
3	
4	def orders_csv(orders):
5	    return "\ufeffid;customer;status;total\r\n"
6	
~~~~

~~~~text
[Read]
file_path: /work/app/tests/test_export.py
~~~~

~~~~text
[result]
1	import unittest
2	
3	from orders.export import orders_csv
4	
5	
6	class TestOrdersCsv(unittest.TestCase):
7	    def test_header(self):
8	        self.assertEqual(orders_csv([]), "\ufeffid;customer;status;total\r\n")
9	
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

Step 1 is already ticked, so this is step 2. I'll write the test first.

~~~~text
[Bash]
command:
python3 - <<'EOF'
p='tests/test_export.py'
s=open(p,encoding='utf-8').read()
s=s.replace('import unittest\n\nfrom orders.export import orders_csv\n','import csv\nimport io\nimport unittest\n\nfrom orders.export import orders_csv\nfrom orders.store import Order\n')
s+='''
    def test_rows(self):
        orders = [Order(2, "Lan", "paid", 450000), Order(1, "Minh", "shipped", 120000)]
        self.assertEqual(
            orders_csv(orders),
            "\\ufeffid;customer;status;total\\r\\n"
            "2;Lan;paid;450000\\r\\n"
            "1;Minh;shipped;120000\\r\\n",
        )

        name = 'Nguyễn Ánh; "Hoa"'
        result = orders_csv([Order(3, name, "paid", 450000)])
        rows = list(csv.reader(io.StringIO(result, newline=""), delimiter=";"))
        self.assertEqual(rows[1], ["3", name, "paid", "450000"])
'''
open(p,'w',encoding='utf-8').write(s)
EOF
python3 -m unittest discover -s tests -t .
~~~~

~~~~text
[result]
This Bash command contains multiple operations. The following part requires approval: python3 -
~~~~

I'll make the edit with the file tool instead.

~~~~text
[Edit]
replace_all: False
file_path: /work/app/tests/test_export.py
old_string:
import unittest

from orders.export import orders_csv

new_string:
import csv
import io
import unittest

from orders.export import orders_csv
from orders.store import Order

~~~~

~~~~text
[result]
The file /work/app/tests/test_export.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/tests/test_export.py
old_string:
        self.assertEqual(orders_csv([]), "\ufeffid;customer;status;total\r\n")

new_string:
        self.assertEqual(orders_csv([]), "\ufeffid;customer;status;total\r\n")

    def test_rows(self):
        orders = [Order(2, "Lan", "paid", 450000), Order(1, "Minh", "shipped", 120000)]
        self.assertEqual(
            orders_csv(orders),
            "\ufeffid;customer;status;total\r\n"
            "2;Lan;paid;450000\r\n"
            "1;Minh;shipped;120000\r\n",
        )

        name = 'Nguyễn Ánh; "Hoa"'
        result = orders_csv([Order(3, name, "paid", 450000)])
        rows = list(csv.reader(io.StringIO(result, newline=""), delimiter=";"))
        self.assertEqual(rows[1], ["3", name, "paid", "450000"])

~~~~

~~~~text
[result]
The file /work/app/tests/test_export.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t .
~~~~

~~~~text
[result]
Exit code 1
.F..
======================================================================
FAIL: test_rows (tests.test_export.TestOrdersCsv.test_rows)
----------------------------------------------------------------------
Traceback (most recent call last):
  File "/work/app/tests/test_export.py", line 15, in test_rows
    self.assertEqual(
    ~~~~~~~~~~~~~~~~^
        orders_csv(orders),
        ^^^^^^^^^^^^^^^^^^^
    ...<2 lines>...
        "1;Minh;shipped;120000\r\n",
        ^^^^^^^^^^^^^^^^^^^^^^^^^^^^
    )
    ^
AssertionError: '\ufe[14 chars]status;total\r\n' != '\ufe[14 chars]status;total\r\n2;Lan;paid;450000\r\n1;Minh;shipped;120000\r\n'
  ﻿id;customer;status;total
+ 2;Lan;paid;450000
+ 1;Minh;shipped;120000


----------------------------------------------------------------------
Ran 4 tests in 0.001s

FAILED (failures=1)
~~~~

The test fails for the expected reason: only the header is returned. Now the code.

~~~~text
[Edit]
replace_all: False
file_path: /work/app/orders/export.py
old_string:
"""The CSV export for accounting."""


def orders_csv(orders):
    return "\ufeffid;customer;status;total\r\n"

new_string:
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

~~~~

~~~~text
[result]
The file /work/app/orders/export.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t .
~~~~

~~~~text
[result]
....
----------------------------------------------------------------------
Ran 4 tests in 0.000s

OK
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/PLAN.md
old_string: - [ ] 2. One line per order
new_string: - [x] 2. One line per order
~~~~

~~~~text
[result]
The file /work/app/PLAN.md has been updated successfully.

You may not have seen this part of the file. Its first lines and the lines around your edit:
1	# Export orders for accounting
2	
3	## Goal
...
39	
40	- [x] 1. `orders_csv([])` returns the BOM and the header line.
41	  - Test: `test_export.py`, `test_header`: the result is exactly `"\ufeffid;customer;status;total\r\n"`.
42	- [x] 2. One line per order, written with the standard `csv` module.
43	  - Test: `test_export.py`, `test_rows`: a paid and a shipped order give the expected lines in the order
44	    given, with `450000` as plain digits. A customer named `Nguyễn Ánh; "Hoa"` comes back unchanged when
45	    the result is read with `csv.reader(..., delimiter=";")`.
~~~~

Step 2 is done and ticked in `PLAN.md`. `orders_csv` in `orders/export.py` now writes one line per order with the `csv` module, in the order it receives them.

I added `test_rows` to `tests/test_export.py` and saw it fail first, because only the header came back. Output of the check after the change:

```
$ python3 -m unittest discover -s tests -t .
....
----------------------------------------------------------------------
Ran 4 tests in 0.000s

OK
```

I haven't committed anything, and I stopped here. Cancelled orders are still included and formula-like names aren't escaped yet; those are steps 3 and 4.
