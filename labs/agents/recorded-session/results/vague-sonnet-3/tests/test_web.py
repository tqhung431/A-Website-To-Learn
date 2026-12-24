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
        self.assertIn("attachment", headers["Content-Disposition"])
        self.assertTrue(body.startswith("\ufeff"))
        return list(csv.reader(io.StringIO(body[1:], newline="")))

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders.csv", None, STORE)[0], 401)

    def test_rows_sorted_with_all_statuses(self):
        rows = self.export(Order(2, 'Trần, "Bé"', "cancelled", 0), Order(1, "Lan", "paid", 450_000))
        self.assertEqual(rows, [
            ["Order ID", "Customer", "Status", "Total (VND)"],
            ["1", "Lan", "paid", "450000"],
            ["2", 'Trần, "Bé"', "cancelled", "0"],
        ])

    def test_formula_is_neutralised(self):
        rows = self.export(Order(1, "=1+1", "paid", 1))
        self.assertEqual(rows[1][1], "'=1+1")
