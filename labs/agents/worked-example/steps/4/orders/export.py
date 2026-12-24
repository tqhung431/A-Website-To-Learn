"""Orders as CSV for the accounting team's Excel."""
import csv
import io
from dataclasses import asdict

FIELDS = ["id", "customer", "status", "total"]


def as_text(s):
    """Excel runs a cell that starts with one of these as a formula; a leading ' keeps it text."""
    return "'" + s if s.startswith(("=", "+", "-", "@", "\t", "\r")) else s


def to_csv(orders):
    rows = [asdict(o) | {"customer": as_text(o.customer)} for o in orders if o.status != "cancelled"]
    out = io.StringIO()
    w = csv.DictWriter(out, fieldnames=FIELDS, delimiter=";", lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    return out.getvalue()
