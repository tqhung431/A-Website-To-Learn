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


class TestOrdersExport(unittest.TestCase):
    HEADER = ["id", "customer", "status", "total"]

    def export(self, *orders):
        status, _, body = handle("GET", "/orders/export.csv", "an", Store(orders))
        self.assertEqual(status, 200)
        # Encode and decode as the download would be: the BOM must lead the bytes.
        data = body.encode("utf-8")
        self.assertTrue(data.startswith(b"\xef\xbb\xbf"))
        return list(csv.reader(io.StringIO(data.decode("utf-8-sig"), newline=""), delimiter=";"))

    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders/export.csv", None, STORE)[0], 401)

    def test_download_headers(self):
        headers = handle("GET", "/orders/export.csv", "an", STORE)[1]
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')

    def test_leaves_out_cancelled_orders(self):
        rows = self.export(
            Order(1, "Lan", "paid", 450_000),
            Order(2, "Minh", "cancelled", 90_000),
            Order(3, "Hoa", "shipped", 120_000),
        )
        self.assertEqual(rows, [self.HEADER, ["1", "Lan", "paid", "450000"], ["3", "Hoa", "shipped", "120000"]])

    def test_semicolon_in_name_stays_in_one_column(self):
        rows = self.export(Order(1, 'Lan; "Shop" Hoa', "paid", 1))
        self.assertEqual(rows[1], ["1", 'Lan; "Shop" Hoa', "paid", "1"])

    def test_vietnamese_name(self):
        rows = self.export(Order(1, "Nguyễn Thị Đượm", "paid", 1))
        self.assertEqual(rows[1][1], "Nguyễn Thị Đượm")

    def test_formula_in_name_is_kept_as_text(self):
        for name in ("=1+1", "+1", "-1", "@SUM(A1)", "\t=1", "\r=1", "\n=1"):
            with self.subTest(name=name):
                self.assertEqual(self.export(Order(1, name, "paid", 1))[1][1], "'" + name)

    def test_no_orders_gives_header_only(self):
        self.assertEqual(self.export(), [self.HEADER])
