# 3-step4

claude-sonnet-5-6, effort medium. Prompt: `prompts/3-step.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Bash]
command: cat PLAN.md; git status --short; git log --oneline | head; ls -la; cat CLAUDE.md 2>/dev/null
~~~~

~~~~text
[result]
Exit code 1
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

For each step: write the test, s
[... cut ...]
~~~~

~~~~text
[Bash]
command: head -n 100 orders/*.py tests/*.py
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
        if order.status == "cancelled":
            continue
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
        return 200, {"
[... cut ...]
~~~~

Step 4 is the first unchecked one. I'll write its test first and watch it fail.

~~~~text
[Bash]
command:
cat >> tests/test_export.py <<'EOF'

    def test_formula_names(self):
        def read_name(name):
            result = orders_csv([Order(1, name, "paid", 450000)])
            rows = list(csv.reader(io.StringIO(result, newline=""), delimiter=";"))
            return rows[1][1]

        for start in ["=", "+", "-", "@", "\t", "\r"]:
            with self.subTest(start=start):
                name = start + "SUM(A1)"
                self.assertEqual(read_name(name), "'" + name)
        self.assertEqual(read_name("Lan"), "Lan")
EOF
python3 -m unittest discover -s tests -t . 2>&1
~~~~

~~~~text
[result]
Exit code 1
.FFFFFF....
======================================================================
FAIL: test_formula_names (tests.test_export.TestOrdersCsv.test_formula_names) (start='=')
----------------------------------------------------------------------
Traceback (most recent call last):
  File "/work/app/tests/test_export.py", line 49, in test_formula_names
    self.assertEqual(read_name(name), "'" + name)
    ~~~~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
AssertionError: '=SUM(A1)' != "'=SUM(A1)"
- =SUM(A1)
+ '=SUM(A1)
? +


======================================================================
FAIL: test_formula_names (tests.test_export.TestOrdersCsv.test_formula_names) (start='+')
----------------------------------------------------------------------
Traceback (most recent call last):
  File "/work/app/tests/test_export.py", line 49, in test_formula_names
    self.assertEqual(read_name(name), "'" + name)
    ~~~~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
AssertionError: '+SUM(A1)' != "'+SUM(A1)"
- +SUM(A1)
+ '+SUM(A1)
? +


============
[... cut ...]
~~~~

All six characters fail for the expected reason: no `'` is added. Now the code.

~~~~text
[Bash]
command:
python3 - <<'EOF'
p='orders/export.py'
s=open(p,encoding='utf-8').read()
s=s.replace('''import io

''','''import io

FORMULA_STARTS = ("=", "+", "-", "@", "\\t", "\\r")

''')
s=s.replace('''        writer.writerow([order.id, order.customer, ''','''        customer = order.customer
        if customer.startswith(FORMULA_STARTS):
            customer = "'" + customer
        writer.writerow([order.id, customer, ''')
open(p,'w',encoding='utf-8').write(s)
EOF
python3 -m unittest discover -s tests -t . 2>&1 && sed -i 's/^- \[ \] 4\./- [x] 4./' PLAN.md && git diff --stat && git diff orders PLAN.md
~~~~

~~~~text
[result]
This Bash command contains multiple operations. The following part requires approval: python3 -
~~~~

The inline script needs approval, so I'll make the change with the file editing tool.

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
5	
6	def orders_csv(orders):
7	    out = io.StringIO()
8	    out.write("\ufeff")
9	    writer = csv.writer(out, delimiter=";", lineterminator="\r\n")
10	    writer.writerow(["id", "customer", "status", "total"])
11	    for order in orders:
12	        if order.status == "cancelled":
13	            continue
14	        writer.writerow([order.id, order.customer, order.status, order.total])
15	    return out.getvalue()
16	
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/orders/export.py
old_string:
import io


def
new_string:
import io

FORMULA_STARTS = ("=", "+", "-", "@", "\t", "\r")


def
~~~~

~~~~text
[result]
The file /work/app/orders/export.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/orders/export.py
old_string:         writer.writerow([order.id, order.customer, 
new_string:
        customer = order.customer
        if customer.startswith(FORMULA_STARTS):
            customer = "'" + customer
        writer.writerow([order.id, customer,
~~~~

~~~~text
[result]
The file /work/app/orders/export.py has been updated successfully. (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t . 2>&1
~~~~

~~~~text
[result]
......
----------------------------------------------------------------------
Ran 6 tests in 0.000s

OK
~~~~

~~~~text
[Edit]
replace_all: False
file_path: /work/app/PLAN.md
old_string: - [ ] 4.
new_string: - [x] 4.
~~~~

~~~~text
[result]
The file /work/app/PLAN.md has been updated successfully.

You may not have seen this part of the file. Its first lines and the lines around your edit:
1	# Export orders for accounting
2	
3	## Goal
...
46	- [x] 3. Cancelled orders are left out.
47	  - Test: `test_export.py`, `test_cancelled_left_out`: of a paid, a shipped and a cancelled order, only
48	    the first two are in the result.
49	- [x] 4. Customer names cannot run as formulas.
50	  - Test: `test_export.py`, `test_formula_names`: for each of the six starting characters, the name comes
51	    back with a leading `'`; `Lan` is unchanged.
52	- [ ] 5. `GET /orders.csv` serves the file.
~~~~

Step 4 is done and ticked in `PLAN.md`. Customer names starting with `=`, `+`, `-`, `@`, tab or carriage return now get a leading `'` in the CSV (`orders/export.py`), and `Lan` is unchanged.

I wrote `test_formula_names` first and saw it fail for all six characters. After the change, `python3 -m unittest discover -s tests -t .` gives:

```
......
----------------------------------------------------------------------
Ran 6 tests in 0.000s

OK
```

I haven't committed. The history has a commit for each earlier step, so if you want one for this, I can make `step 4`.

I've stopped here; step 5, the `GET /orders.csv` route, is next.
