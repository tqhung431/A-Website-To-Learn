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
        body = handle("GET", "/orders", "an", STORE)[2]
        self.assertIn('href="/orders/export.csv"', body)


HEADER = "\ufeffid;customer;status;total\r\n"


class TestExport(unittest.TestCase):
    def export(self, *orders):
        status, _, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        return body

    def rows(self, *orders):
        text = self.export(*orders).removeprefix("\ufeff")
        return list(csv.reader(io.StringIO(text, newline=""), delimiter=";"))[1:]

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders/export.csv", None, STORE)[0], 401)

    def test_headers(self):
        headers = handle("GET", "/orders/export.csv", "an", STORE)[1]
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')

    def test_cancelled_order_left_out(self):
        body = self.export(Order(1, "Lan", "paid", 450_000),
                           Order(2, "Minh", "cancelled", 90_000),
                           Order(3, "Hoa", "shipped", 120_000))
        self.assertEqual(body, HEADER + "1;Lan;paid;450000\r\n3;Hoa;shipped;120000\r\n")

    def test_semicolon_in_name(self):
        order = Order(1, 'Lan; "Minh"', "paid", 5)
        self.assertEqual(self.rows(order), [["1", 'Lan; "Minh"', "paid", "5"]])

    def test_vietnamese_name(self):
        body = self.export(Order(1, "Nguyễn Thị Hồng Đào", "paid", 5))
        self.assertIn(";Nguyễn Thị Hồng Đào;", body)
        self.assertTrue(body.encode("utf-8").startswith(b"\xef\xbb\xbf"))

    def test_formula_in_name_kept_as_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(A1)", "\t=1", "\r=1", "\n=1", "＝1"):
            with self.subTest(name=name):
                self.assertEqual(self.rows(Order(1, name, "paid", 5))[0][1], "'" + name)

    def test_no_orders(self):
        self.assertEqual(self.export(), HEADER)
