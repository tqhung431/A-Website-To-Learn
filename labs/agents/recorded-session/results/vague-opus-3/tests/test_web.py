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
        status, headers, body = handle("GET", "/orders.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        self.assertIn("text/csv", headers["Content-Type"])
        self.assertIn("orders.csv", headers["Content-Disposition"])
        self.assertTrue(body.startswith("\ufeff"))
        return list(csv.reader(io.StringIO(body[1:], newline="")))

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders.csv", None, STORE)[0], 401)

    def test_exports_every_order(self):
        self.assertEqual(self.rows(
            Order(2, 'Nguyễn "Tý", Ltd', "cancelled", 90_000),
            Order(1, "Lan", "paid", 450_000),
        ), [
            ["Order ID", "Customer", "Status", "Total (VND)"],
            ["1", "Lan", "paid", "450000"],
            ["2", 'Nguyễn "Tý", Ltd', "cancelled", "90000"],
        ])

    def test_customer_name_is_not_run_as_formula(self):
        self.assertEqual(self.rows(Order(1, "=1+1", "paid", 1))[1][1], "'=1+1")
