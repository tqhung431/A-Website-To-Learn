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

    def test_export_link(self):
        body = handle("GET", "/orders", "an", STORE)[2]
        self.assertIn('<a href="/orders.csv">Export to Excel</a>', body)


class TestCsvDownload(unittest.TestCase):
    def test_csv_download(self):
        store = Store([Order(2, "Minh", "shipped", 120_000), Order(1, "Lan", "paid", 450_000)])
        status, headers, body = handle("GET", "/orders.csv", "an", store)
        self.assertEqual(status, 200)
        self.assertEqual(headers["Content-Type"], "text/csv; charset=utf-8")
        self.assertEqual(headers["Content-Disposition"], 'attachment; filename="orders.csv"')
        self.assertEqual(body, "\ufeffid;customer;status;total\r\n1;Lan;paid;450000\r\n2;Minh;shipped;120000\r\n")
        self.assertEqual(handle("GET", "/orders.csv", None, store)[0], 401)
