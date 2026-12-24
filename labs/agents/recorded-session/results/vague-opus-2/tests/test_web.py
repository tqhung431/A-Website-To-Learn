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
    def export(self, *orders):
        status, headers, body = handle("GET", "/orders.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertIn("orders.csv", headers["Content-Disposition"])
        self.assertTrue(body.startswith("\ufeff"))
        return list(csv.reader(io.StringIO(body[1:], newline="")))

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders.csv", None, STORE)[0], 401)

    def test_exports_all_orders(self):
        rows = self.export(
            Order(2, 'Công ty "Hoa", Huế', "cancelled", 90_000),
            Order(1, "Nguyễn Lan", "paid", 450_000),
        )
        self.assertEqual(rows, [
            ["Order ID", "Customer", "Status", "Total (VND)"],
            ["1", "Nguyễn Lan", "paid", "450000"],
            ["2", 'Công ty "Hoa", Huế', "cancelled", "90000"],
        ])

    def test_customer_name_is_not_run_as_a_formula(self):
        for name in ("=1+1", "+1", "-1", "@SUM(A1)", " =1+1", "\t=1"):
            with self.subTest(name=name):
                self.assertEqual(self.export(Order(1, name, "paid", 1))[1][1], "'" + name)
