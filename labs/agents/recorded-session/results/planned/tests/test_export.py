import csv
import io
import unittest

from orders.export import orders_csv
from orders.store import Order


class TestOrdersCsv(unittest.TestCase):
    def test_header(self):
        self.assertEqual(orders_csv([]), "\ufeffid;customer;status;total\r\n")

    def test_rows(self):
        orders = [Order(2, "Lan", "paid", 450000), Order(1, "Minh", "shipped", 120000)]
        self.assertEqual(
            orders_csv(orders),
            "\ufeffid;customer;status;total\r\n"
            "2;Lan;paid;450000\r\n"
            "1;Minh;shipped;120000\r\n",
        )

        name = 'Nguyễn Ánh; "Hoa"'
        result = orders_csv([Order(3, name, "paid", 450000)])
        rows = list(csv.reader(io.StringIO(result, newline=""), delimiter=";"))
        self.assertEqual(rows[1], ["3", name, "paid", "450000"])

    def test_cancelled_left_out(self):
        orders = [
            Order(1, "Lan", "paid", 450000),
            Order(2, "Minh", "shipped", 120000),
            Order(3, "Hoa", "cancelled", 90000),
        ]
        self.assertEqual(
            orders_csv(orders),
            "\ufeffid;customer;status;total\r\n"
            "1;Lan;paid;450000\r\n"
            "2;Minh;shipped;120000\r\n",
        )

    def test_formula_names(self):
        def read_name(name):
            result = orders_csv([Order(1, name, "paid", 450000)])
            rows = list(csv.reader(io.StringIO(result, newline=""), delimiter=";"))
            return rows[1][1]

        for start in ["=", "+", "-", "@", "\t", "\r"]:
            with self.subTest(start=start):
                name = start + "SUM(A1)"
                self.assertEqual(read_name(name), "'" + name)
        self.assertEqual(read_name("Lan"), "Lan")
