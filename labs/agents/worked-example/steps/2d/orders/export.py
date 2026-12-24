"""Orders as CSV for the accounting team's Excel."""
import csv
import io
from dataclasses import asdict

FIELDS = ["id", "customer", "status", "total"]


def to_csv(orders):
    rows = [asdict(o) for o in orders if o.status != "cancelled"]
    out = io.StringIO()
    w = csv.DictWriter(out, fieldnames=FIELDS, delimiter=";", lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
    return out.getvalue()
