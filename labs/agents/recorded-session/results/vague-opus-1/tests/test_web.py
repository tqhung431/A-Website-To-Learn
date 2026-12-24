import csv
import io
import unittest

from orders.store import Order, Store
from orders.web import handle

STORE = Store([Order(1, "Lan", "paid", 450_000)])


class TestOrdersPage(unittest.TestCase):
    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders", None, STORE)[0], 401)

    def test_lists_orders(self):
        status, _, body = handle("GET", "/orders", "an", STORE)
        self.assertEqual(status, 200)
        self.assertIn("<td>Lan</td>", body)


class TestOrdersCsv(unittest.TestCase):
    def rows(self, *orders):
        body = handle("GET", "/orders.csv", "an", Store(orders))[2]
        self.assertTrue(body.startswith("\ufeff"))
        return list(csv.reader(io.StringIO(body[1:], newline="")))

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders.csv", None, STORE)[0], 401)

    def test_downloads_as_csv(self):
        status, headers, _ = handle("GET", "/orders.csv", "an", STORE)
        self.assertEqual(status, 200)
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertIn("orders.csv", headers["Content-Disposition"])

    def test_rows(self):
        rows = self.rows(Order(2, 'Hoa, "Trần"', "cancelled", 90_000), Order(1, "Lan", "paid", 450_000))
        self.assertEqual(rows, [
            ["Order ID", "Customer", "Status", "Total (VND)"],
            ["1", "Lan", "paid", "450000"],
            ["2", 'Hoa, "Trần"', "cancelled", "90000"],
        ])

    def test_formula_in_name_is_not_run(self):
        self.assertEqual(self.rows(Order(1, "=1+1", "paid", 1))[1][1], "'=1+1")
