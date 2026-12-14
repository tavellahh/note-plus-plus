"""Small inventory service used to show off syntax highlighting."""

from dataclasses import dataclass, field
from decimal import Decimal


@dataclass
class Item:
    sku: str
    name: str
    price: Decimal
    stock: int = 0
    tags: list[str] = field(default_factory=list)

    def total_value(self) -> Decimal:
        return self.price * self.stock


class Inventory:
    def __init__(self):
        self._items: dict[str, Item] = {}

    def add(self, item: Item) -> None:
        if item.sku in self._items:
            raise ValueError(f"duplicate SKU: {item.sku}")
        self._items[item.sku] = item

    def low_stock(self, threshold: int = 5) -> list[Item]:
        # TODO: let callers choose the sort order
        return sorted(
            (i for i in self._items.values() if i.stock < threshold),
            key=lambda i: i.stock,
        )

    def value(self) -> Decimal:
        return sum((i.total_value() for i in self._items.values()), Decimal("0"))


if __name__ == "__main__":
    shop = Inventory()
    shop.add(Item("A-100", "Notebook", Decimal("4.50"), stock=42, tags=["paper"]))
    shop.add(Item("B-200", "Fountain pen", Decimal("23.90"), stock=3))
    print(f"Total value: {shop.value():.2f}")
    for item in shop.low_stock():
        print("Reorder", item.name)
