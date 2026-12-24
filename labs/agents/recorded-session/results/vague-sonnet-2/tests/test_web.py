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
    def test_login_needed(self):
        self.assertEqual(handle("GET", "/orders.csv", None, STORE)[0], 401)

    def test_exports_orders_for_excel(self):
        store = Store([
            Order(2, "=1+1", "cancelled", 0),
            Order(1, 'Hùng, "An" Co', "paid", 450_000),
        ])
        status, headers, body = handle("GET", "/orders.csv", "an", store)
        self.assertEqual(status, 200)
        self.assertIn("attachment", headers["Content-Disposition"])
        self.assertEqual(body, (
            "\ufeffOrder ID,Customer,Status,Total (VND)\r\n"
            '1,"Hùng, ""An"" Co",paid,450000\r\n'
            "2,'=1+1,cancelled,0\r\n"
        ))
