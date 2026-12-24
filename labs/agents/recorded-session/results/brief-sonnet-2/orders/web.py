"""The orders pages. handle() takes a request and returns (status, headers, body)."""
import csv
import io
from html import escape

# A cell starting with one of these can be run by Excel as a formula.
FORMULA_STARTS = ("=", "+", "-", "@", "\t", "\r", "\n", "\uff1d", "\uff0b", "\uff0d", "\uff20")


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
    link = '<p><a href="/orders/export.csv">Download CSV</a></p>'
    return f"<h1>Orders</h1>{link}<table>{rows}</table>"


def orders_csv(orders):
    out = io.StringIO()
    out.write("\ufeff")  # byte order mark, so Excel reads the file as UTF-8
    writer = csv.writer(out, delimiter=";")
    writer.writerow(["id", "customer", "status", "total"])
    for o in orders:
        if o.status != "cancelled":
            writer.writerow([o.id, as_text(o.customer), o.status, o.total])
    return out.getvalue()


def as_text(value):
    """Prefix an apostrophe to a value Excel could take for a formula."""
    return "'" + value if value.startswith(FORMULA_STARTS) else value
