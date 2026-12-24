"""Orders, kept in memory."""
from dataclasses import dataclass


@dataclass
class Order:
    id: int
    customer: str
    status: str          # "paid", "shipped" or "cancelled"
    total: int           # dong


class Store:
    def __init__(self, orders=()):
        self.orders = list(orders)

    def all(self):
        return sorted(self.orders, key=lambda o: o.id)
