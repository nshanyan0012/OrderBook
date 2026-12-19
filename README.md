# OrderBook — Limit Order Book & Matching Engine (C++17)

A limit order book with **price-time priority** matching, the core component of every stock / crypto exchange.

## Features
- Limit and market orders, cancel and modify
- Price-time priority: best price first, then oldest order (FIFO) at that price
- O(log P) insert (P = number of price levels), O(1) order lookup for cancel
- Market depth (aggregated quantity per price level), best bid / ask, spread
- Observer pattern for trade notifications (`TradeListener` → console logger, recorder)
- Input validation with exceptions, unit tests and a benchmark

## Design
| Component | Data structure | Why |
|---|---|---|
| Bids | `std::map<Price, std::list<Order>, std::greater<>>` | sorted high → low, best bid = `begin()` |
| Asks | `std::map<Price, std::list<Order>>` | sorted low → high, best ask = `begin()` |
| Price level | `std::list<Order>` | FIFO queue; iterators stay valid after other erasures |
| Order index | `std::unordered_map<OrderId, Location>` | O(1) jump to an order's list node for cancel |

Prices are stored as integer ticks (`int64_t`) to avoid floating-point rounding.

```
include/Order.hpp          Order, Trade, enums
include/TradeListener.hpp  observer interface + implementations
include/OrderBook.hpp      OrderBook class
src/OrderBook.cpp          matching logic (templated over the book side)
src/main.cpp               interactive CLI
tests/test_orderbook.cpp   unit tests + benchmark
```

## Build & run
```bash
cmake -S . -B build
cmake --build build
./build/orderbook_tests
./build/orderbook_cli
```

## Example session
```
> SELL 1 101 10
> SELL 2 102 5
> BUY 3 100 8
> BUY 4 101 4
TRADE buy#4 sell#1 4 @ 101
> MBUY 5 8
TRADE buy#5 sell#1 6 @ 101
TRADE buy#5 sell#2 2 @ 102
> BOOK
---------- ASKS ----------
       102         3  (1 orders)
---------- BIDS ----------
       100         8  (1 orders)
spread: 2
```

## Performance
500,000 random limit orders (≈390,000 trades) are processed in under 100 ms on a single core (Release build).

## Concepts used
OOP (encapsulation, interfaces, polymorphism), STL containers and algorithms, templates, lambdas,
smart pointers (`shared_ptr` listeners), `std::optional`, exceptions, CMake, unit testing.
