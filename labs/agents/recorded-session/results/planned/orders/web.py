"""The orders pages. handle() takes a request and returns (status, headers, body)."""
from html import escape

from orders.export import orders_csv


def handle(method, path, user, store):
    if user is None:
        return 401, {}, "log in first"
    if (method, path) == ("GET", "/orders"):
        return 200, {"Content-Type": "text/html; charset=utf-8"}, orders_page(store.all())
    if (method, path) == ("GET", "/orders.csv"):
        headers = {"Content-Type": "text/csv; charset=utf-8",
                   "Content-Disposition": 'attachment; filename="orders.csv"'}
        return 200, headers, orders_csv(store.all())
    return 404, {}, "not found"


def orders_page(orders):
    rows = "".join(f"<tr><td>{o.id}</td><td>{escape(o.customer)}</td><td>{o.total}</td></tr>" for o in orders)
    return f'<h1>Orders</h1><a href="/orders.csv">Export to Excel</a><table>{rows}</table>'
