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


class TestExport(unittest.TestCase):
    HEADER = "\ufeffid;customer;status;total\r\n"

    def export(self, *orders):
        status, _, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        return body

    def rows(self, *orders):
        text = self.export(*orders).removeprefix("\ufeff")
        return list(csv.reader(io.StringIO(text, newline=""), delimiter=";"))[1:]

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders/export.csv", None, STORE)[0], 401)

    def test_download_headers(self):
        headers = handle("GET", "/orders/export.csv", "an", STORE)[1]
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')

    def test_cancelled_order_left_out(self):
        body = self.export(Order(1, "Lan", "paid", 450_000),
                           Order(2, "Minh", "cancelled", 90_000),
                           Order(3, "Hoa", "shipped", 120_000))
        self.assertEqual(body, self.HEADER + "1;Lan;paid;450000\r\n3;Hoa;shipped;120000\r\n")

    def test_separator_in_name(self):
        name = 'Lan; "Shop" Hoa'
        self.assertEqual(self.rows(Order(1, name, "paid", 1)), [["1", name, "paid", "1"]])

    def test_vietnamese_name(self):
        data = self.export(Order(1, "Nguyễn Thị Ánh Đào", "paid", 1)).encode("utf-8")
        self.assertTrue(data.startswith(b"\xef\xbb\xbf"))
        self.assertIn("Nguyễn Thị Ánh Đào", data.decode("utf-8-sig"))

    def test_formula_in_name_is_kept_as_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(A1)", "\t=1", "\r=1", "\n=1", "\uff1d1"):
            with self.subTest(name=name):
                self.assertEqual(self.rows(Order(1, name, "paid", 1))[0][1], "'" + name)

    def test_no_orders(self):
        self.assertEqual(self.export(), self.HEADER)

    def test_link_on_orders_page(self):
        body = handle("GET", "/orders", "an", STORE)[2]
        self.assertIn('href="/orders/export.csv"', body)
