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

    def test_links_to_export(self):
        self.assertIn('href="/orders/export.csv"', handle("GET", "/orders", "an", STORE)[2])


class TestExport(unittest.TestCase):
    HEADER = ["id", "customer", "status", "total"]

    def export(self, *orders):
        status, headers, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertIn("attachment", headers["Content-Disposition"])
        return body

    def rows(self, *orders):
        body = self.export(*orders).removeprefix("\ufeff")
        return list(csv.reader(io.StringIO(body, newline=""), delimiter=";"))

    def test_login_needed(self):
        status, _, body = handle("GET", "/orders/export.csv", None, STORE)
        self.assertEqual(status, 401)
        self.assertNotIn("Lan", body)

    def test_cancelled_order_left_out(self):
        rows = self.rows(
            Order(1, "Lan", "paid", 450_000),
            Order(2, "Minh", "cancelled", 100_000),
            Order(3, "Hoa", "shipped", 200_000),
        )
        self.assertEqual(rows, [self.HEADER, ["1", "Lan", "paid", "450000"], ["3", "Hoa", "shipped", "200000"]])

    def test_semicolon_in_name(self):
        body = self.export(Order(1, "Lan; Minh", "paid", 5))
        self.assertIn('1;"Lan; Minh";paid;5\r\n', body)

    def test_vietnamese_name(self):
        body = self.export(Order(1, "Nguyễn Thị Ánh", "paid", 5))
        self.assertTrue(body.encode("utf-8").startswith(b"\xef\xbb\xbf"))
        self.assertIn("1;Nguyễn Thị Ánh;paid;5\r\n", body)

    def test_no_orders(self):
        self.assertEqual(self.export(), "\ufeffid;customer;status;total\r\n")

    def test_formula_in_name_is_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(A1)", "\t=1+1", " =1+1"):
            with self.subTest(name=name):
                self.assertEqual(self.rows(Order(1, name, "paid", 5))[1][1], "'" + name)
