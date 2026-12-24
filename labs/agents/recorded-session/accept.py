"""Acceptance checks for the CSV export, written by the reviewer. No run saw them."""
import csv
import io
import re
import sys

sys.path.insert(0, sys.argv[1])
from orders.store import Order, Store
from orders.web import handle


def get(*orders, user="an"):
    """Follow the export link on the orders page, wherever it points."""
    href = re.search(r'href="([^"]+)"', handle("GET", "/orders", "an", Store())[2]).group(1)
    return handle("GET", href, user, Store(orders))


def rows(*orders):
    text = get(*orders)[2].lstrip("\ufeff")
    sep = ";" if ";" in text.splitlines()[0] else ","     # judge the separator in its own check only
    return list(csv.reader(io.StringIO(text, newline=""), delimiter=sep))


CHECKS = {
    "login needed": lambda: get(user=None)[0] == 401,
    "separator": lambda: ";" in get()[2].splitlines()[0],
    "cancelled": lambda: len(rows(Order(1, "Lan", "paid", 1), Order(2, "Hoa", "cancelled", 1))) == 2,
    "; in a name": lambda: rows(Order(1, 'A; "B"', "paid", 1))[1][1] == 'A; "B"',
    "no orders": lambda: get()[0] == 200 and len(rows()) == 1,
    "marked utf-8": lambda: get()[2].startswith("\ufeff"),
    "no formulas": lambda: all(rows(Order(1, n, "paid", 1))[1][1] == "'" + n for n in ("=1+1", "+1", "-1", "@A1")),
}

failed = [name for name, check in CHECKS.items() if not check()]
print(f"{len(CHECKS) - len(failed)}/{len(CHECKS)}", "wrong: " + ", ".join(failed) if failed else "")
