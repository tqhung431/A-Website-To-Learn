"""The orders pages. handle() takes a request and returns (status, headers, body)."""
import csv
import io
from html import escape


def handle(method, path, user, store):
    if user is None:
        return 401, {}, "log in first"
    if (method, path) == ("GET", "/orders"):
        return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store.all())
    if (method, path) == ("GET", "/orders.csv"):
        headers = {
            "Content-Type": "text/csv; charset=utf-8",
            "Content-Disposition": 'attachment; filename="orders.csv"',
        }
        return 200, headers, orders_csv(store.all())
    return 404, {}, "not found"


def orders_page(orders):
    rows = "".join(f"<tr><td>{o.id}</td><td>{escape(o.customer)}</td><td>{o.total}</td></tr>" for o in orders)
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
