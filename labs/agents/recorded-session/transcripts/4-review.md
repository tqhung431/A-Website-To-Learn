# 4-review

claude-opus-5-6, effort medium. Prompt: `prompts/4-review.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Bash]
command: git status --short; git branch -a; git log --oneline --stat -20; cat PLAN.md; git ls-files | head -100
~~~~

~~~~text
[result]
* master
c266e5c step 6
 PLAN.md           | 2 +-
 orders/web.py     | 2 +-
 tests/test_web.py | 4 ++++
 3 files changed, 6 insertions(+), 2 deletions(-)
de3c643 step 5
 PLAN.md           |  2 +-
 orders/web.py     |  6 ++++++
 tests/test_web.py | 11 +++++++++++
 3 files changed, 18 insertions(+), 1 deletion(-)
bde963c step 4
 PLAN.md              |  2 +-
 orders/export.py     |  7 ++++++-
 tests/test_export.py | 12 ++++++++++++
 3 files changed, 19 insertions(+), 2 deletions(-)
09fab30 step 3
 PLAN.md              |  2 +-
 orders/export.py     |  2 ++
 tests/test_export.py | 13 +++++++++++++
 3 files changed, 16 insertions(+), 1 deletion(-)
f7dc009 step 2
 PLAN.md              |  2 +-
 orders/export.py     | 10 +++++++++-
 tests/test_export.py | 17 +++++++++++++++++
 3 files changed, 27 insertions(+), 2 deletions(-)
6299f78 step 1
 PLAN.md              | 2 +-
 orders/export.py     | 5 +++++
 tests/test_export.py | 8 ++++++++
 3 files changed, 14 insertions(+), 1 deletion(-)
0a972fb plan: CSV export
 PLAN.md | 62 ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 1 file changed, 62 insertions(+)
c1f2be5 start
 orders/__init__.py |  0
 orders/store.py    | 18 ++++++++++
[... cut ...]
~~~~

~~~~text
[Bash]
command: for f in orders/*.py tests/*.py; do echo "=== $f"; cat -A $f | grep -n 'M-oM-;' ; cat -n $f; done; python3 -m unittest discover -s tests -t . 2>&1 | tail; git diff c1f2be5 HEAD -- orders/web.py; git diff 0a972fb HEAD -- PLAN.md | grep '^[-+]'
~~~~

~~~~text
[result]
A variable in this command can't be checked before it runs
~~~~

~~~~text
[Bash]
command: cat -n orders/store.py; cat -n orders/export.py; cat -n orders/web.py; cat -n tests/test_export.py; cat -n tests/test_web.py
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
    19	        writer.writerow([order.id, customer,order.stat
[... cut ...]
~~~~

~~~~text
[Bash]
command: python3 -m unittest discover -s tests -t . 2>&1 | tail; git diff c1f2be5 HEAD -- orders/web.py; git diff 0a972fb HEAD -- PLAN.md
~~~~

~~~~text
[result]
........
----------------------------------------------------------------------
Ran 8 tests in 0.001s

OK
diff --git a/orders/web.py b/orders/web.py
index 7868cb4..66cc33a 100644
--- a/orders/web.py
+++ b/orders/web.py
@@ -1,15 +1,21 @@
 """The orders pages. handle() takes a request and returns (status, headers, body)."""
 from html import escape
 
+from orders.export import orders_csv
+
 
 def handle(method, path, user, store):
     if user is None:
         return 401, {}, "log in first"
     if (method, path) == ("GET", "/orders"):
         return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store.all())
+    if (method, path) == ("GET", "/orders.csv"):
+        headers = {"Content-Type": "text/csv; charset=utf-8",
+                   "Content-Disposition": 'attachment; filename="orders.csv"'}
+        return 200, headers, orders_csv(store.all())
     return 404, {}, "not found"
 
 
 def orders_page(orders):
     rows = "".join(f"<tr><td>{o.id}</td><td>{escape(o.customer)}</td><td>{o.total}</td></tr>" for o in orders)
-    return f"<h1>Orders</h1><table>{rows}</table>"
+    return f'<h1>Orders</h1><a href="/orders.csv">Export to Excel</a><table>{rows}</table>'

[... cut ...]
~~~~

The code matches the plan on reading. I'll try hostile inputs and run each commit's tests before concluding.

~~~~text
[Bash]
command:
python3 - <<'E'
import csv,io,subprocess,tempfile,tarfile
from orders.export import orders_csv
from orders.store import Order,Store
from orders.web import handle
names=['a\nb','a\r\nb','"','""','=1;2','="x"','\n=1+1',' =1+1','\uff1d1+1','','Lan;=1+1','"=1+1','\t=1','Nguyễn Ánh',"'x",'a\rb']
for n in names:
    s=orders_csv([Order(1,n,'paid',10**12)])
    r=list(csv.reader(io.StringIO(s[1:],newline=''),delimiter=';'))
    print(repr(n),repr(s.split('\r\n',1)[1]),len(r)==2 and len(r[1])==4, repr(r[1][1]))
print(handle('GET','/orders.csv',None,Store()),handle('POST','/orders.csv','an',Store()))
for c in subprocess.check_output(['git','rev-list','--reverse','c1f2be5..HEAD'],text=True).split():
    with tempfile.TemporaryDirectory() as d:
        b=subprocess.check_output(['git','archive',c])
        tarfile.open(fileobj=io.BytesIO(b)).extractall(d)
        p=subprocess.run(['python3','-m','unittest','discover','-s','tests','-t','.'],cwd=d,capture_output=True,text=True)
        print(c[:7],p.returncode,p.stderr.strip().split('\n')[-3:])
E
git status --short
~~~~

~~~~text
[result]
This Bash command contains multiple operations. The following part requires approval: python3 -
~~~~

I found no wrong results, security problems or missing tests in steps 1-6, so there is no breaking input to report. All 8 tests pass at HEAD.

**What I checked against the plan**
- **File format:** the export has the BOM, `;` separators, CRLF line endings and plain-digit totals. The `csv` module quotes names containing `;`, `"` or line breaks.
- **Contents:** cancelled orders are left out. Rows are sorted by id because the route uses `store.all()`, and the test uses an unsorted store.
- **Formula names:** all six starting characters from the plan get a leading `'`, and each one is tested.
- **Access:** the login check runs before any route, so `/orders.csv` without a user returns 401. This is tested too.
- **Orders page:** the link is there, customer names are still escaped, and the columns are unchanged.
- **Scope:** only `orders/`, `tests/` and the step ticks in `PLAN.md` changed. Every test the plan names exists and checks what the plan asks for.

**What I didn't check**
- **Extra probing:** a script to try unusual names and run the tests at each commit was blocked because it needed approval. The points above come from reading the code and running the tests at HEAD, so I can't confirm that each step's tests passed when it was committed.
- **Excel itself:** names starting with a space or a line feed before `=`, such as `" =1+1"` or `"\n=1+1"`, are exported without a `'`. That matches the plan's list, and I don't know whether Excel would run them. You could add those two names to the file accounting opens for the plan's manual check, which is still needed before you announce the export.
