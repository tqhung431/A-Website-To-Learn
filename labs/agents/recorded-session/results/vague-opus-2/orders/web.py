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
    return f'<h1>Orders</h1><p><a href="/orders.csv">Download CSV</a></p><table>{rows}</table>'


def orders_csv(orders):
    out = io.StringIO(newline="")
    out.write("\ufeff")  # without a BOM, Excel garbles accented names
    writer = csv.writer(out)
    writer.writerow(["Order ID", "Customer", "Status", "Total (VND)"])
    for o in orders:
        writer.writerow([o.id, excel_text(o.customer), o.status, o.total])
    return out.getvalue()


def excel_text(value):
    """Prefix text that Excel would otherwise run as a formula."""
    if value.lstrip().startswith(("=", "+", "-", "@")):
        return "'" + value
    return value
