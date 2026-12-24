import unittest

from orders.export import to_csv
from orders.store import Order

ORDERS = [
    Order(1, "Lan", "paid", 450_000),
    Order(2, "Minh; Co", "shipped", 1_200_000),
    Order(3, "Hoa", "cancelled", 90_000),
]


class TestToCsv(unittest.TestCase):
    def test_rows(self):
        self.assertEqual(to_csv(ORDERS).splitlines(), [
            "id;customer;status;total",
            "1;Lan;paid;450000",
            '2;"Minh; Co";shipped;1200000',
        ])

    def test_no_orders(self):
        self.assertEqual(to_csv([]), "id;customer;status;total\n")

    def test_customer_name_is_not_a_formula(self):
        rows = to_csv([Order(7, '=HYPERLINK("http://evil.example")', "paid", 1_000)])
        self.assertIn("'=HYPERLINK", rows)
