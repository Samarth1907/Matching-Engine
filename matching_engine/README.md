# Matching Engine – C++ Starter Code

Read the problem statement PDF first: it explains the matching and
quantity-sharing rules. This repository provides the basic order/trade types,
the `OrderBook` shell, the `executeTrade` entry point, and public tests.

## Your task

Design and implement `OrderBook` and **`executeTrade`**:

```cpp
std::vector<Trade> executeTrade(Order order, OrderBook& book);
```

* `order` – the incoming order (passed by value, not yet in the book).
* `book`  – the current order book. Update it **in place**.
* returns – the trades caused by this order, in the order described in the statement.

You are free to design `OrderBook`'s internal data structures and add any
methods, classes, or source files you need (under `include/` and `src/`).
Keep `Side`, `Order`, `Trade`, the `executeTrade` signature, and `OrderBook`'s
default constructor and `allOrders()` method intact so the test suite can
compile and inspect the resting orders remaining in the book (`remaining > 0`).

## Layout

```
include/engine/
  side.hpp        enum class Side { Buy, Sell }
  order.hpp       struct Order: id, side, price, quantity, timestamp, remaining
  trade.hpp       struct Trade: buyOrderId, sellOrderId, price, quantity
  order_book.hpp  class OrderBook (design your data structures here)
  matching.hpp    declaration of executeTrade
src/
  order_book.cpp  OrderBook implementation
  matching.cpp    executeTrade implementation
tests/            public tests (the grader uses more)
run_examples.cpp  prints the examples from the problem statement
```

## Build and run

```bash
make test       # build and run the public tests
make examples   # run the examples from the problem statement
```

Requires a C++17 compiler (g++ / clang++) and make. The Makefile compiles all
`src/*.cpp` files automatically.

## Limits

Prices and quantities are positive integers, with **quantity <= 1e9** and price <= 1e9,
so a product of two quantities fits in `int64_t`. Use integer arithmetic only.
