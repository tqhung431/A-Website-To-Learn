"""The CSV export for accounting."""
import csv
import io

FORMULA_STARTS = ("=", "+", "-", "@", "\t", "\r")


def orders_csv(orders):
    out = io.StringIO()
    out.write("\ufeff")
    writer = csv.writer(out, delimiter=";", lineterminator="\r\n")
    writer.writerow(["id", "customer", "status", "total"])
    for order in orders:
        if order.status == "cancelled":
            continue
        customer = order.customer
        if customer.startswith(FORMULA_STARTS):
            customer = "'" + customer
        writer.writerow([order.id, customer,order.status, order.total])
    return out.getvalue()
