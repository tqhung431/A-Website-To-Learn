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
        return handle("GET", "/orders.csv", "an", Store(orders))

    def rows(self, body):
        return list(csv.reader(io.StringIO(body.removeprefix("\ufeff"), newline="")))

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders.csv", None, STORE)[0], 401)

    def test_downloads_all_orders(self):
        status, headers, body = self.export(
            Order(2, "Trần, Đức", "cancelled", 90_000), Order(1, "Lan", "paid", 450_000))
        self.assertEqual(status, 200)
        self.assertIn("attachment", headers["Content-Disposition"])
        self.assertTrue(body.startswith("\ufeff"))
        self.assertEqual(self.rows(body), [
            ["Order ID", "Customer", "Status", "Total (VND)"],
            ["1", "Lan", "paid", "450000"],
            ["2", "Trần, Đức", "cancelled", "90000"],
        ])

    def test_formula_is_kept_as_text(self):
        body = self.export(Order(1, "=1+1", "paid", 1))[2]
        self.assertEqual(self.rows(body)[1][1], "'=1+1")
