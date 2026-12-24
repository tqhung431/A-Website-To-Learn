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

    def test_links_to_the_export(self):
        self.assertIn('<a href="/orders/export.csv">', handle("GET", "/orders", "an", STORE)[2])


class TestExportEndpoint(unittest.TestCase):
    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders/export.csv", None, STORE)[0], 401)

    def test_csv(self):
        status, headers, body = handle("GET", "/orders/export.csv", "an", STORE)
        self.assertEqual((status, headers["Content-Type"]), (200, "text/csv; charset=utf-8"))
        self.assertIn("1;Lan;paid;450000", body)
        self.assertTrue(body.startswith("\ufeff"))

    def test_no_orders_gives_only_the_header(self):
        status, _, body = handle("GET", "/orders/export.csv", "an", Store())
        self.assertEqual((status, body), (200, "\ufeffid;customer;status;total\n"))
