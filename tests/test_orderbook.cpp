#include "OrderBook.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace ob;

static void testRestingAndBestPrices() {
    OrderBook book;
    book.addLimitOrder(1, Side::Buy, 100, 10);
    book.addLimitOrder(2, Side::Buy, 101, 5);
    book.addLimitOrder(3, Side::Sell, 105, 7);
    assert(book.bestBid() == 101);
    assert(book.bestAsk() == 105);
    assert(book.spread() == 4);
    assert(book.orderCount() == 3);
}

static void testFullAndPartialFill() {
    OrderBook book;
    book.addLimitOrder(1, Side::Sell, 100, 10);
    auto trades = book.addLimitOrder(2, Side::Buy, 100, 4);
    assert(trades.size() == 1);
    assert(trades[0].quantity == 4 && trades[0].price == 100);
    assert(book.depth(Side::Sell, 1)[0].totalQty == 6);
    assert(!book.contains(2));      // fully filled, never rests
}

static void testPriceTimePriority() {
    OrderBook book;
    book.addLimitOrder(1, Side::Sell, 100, 5);
    book.addLimitOrder(2, Side::Sell, 100, 5);   // same price, later
    book.addLimitOrder(3, Side::Sell, 99, 5);    // better price
    auto trades = book.addLimitOrder(4, Side::Buy, 100, 12);
    assert(trades.size() == 3);
    assert(trades[0].sellOrderId == 3 && trades[0].price == 99);   // best price first
    assert(trades[1].sellOrderId == 1);                            // then oldest
    assert(trades[2].sellOrderId == 2 && trades[2].quantity == 2);
}

static void testMarketOrderDoesNotRest() {
    OrderBook book;
    book.addLimitOrder(1, Side::Buy, 100, 3);
    auto trades = book.addMarketOrder(2, Side::Sell, 10);
    assert(trades.size() == 1 && trades[0].quantity == 3);
    assert(book.orderCount() == 0);
}

static void testCancelAndModify() {
    OrderBook book;
    book.addLimitOrder(1, Side::Buy, 100, 10);
    book.addLimitOrder(2, Side::Buy, 100, 10);
    assert(book.cancelOrder(1));
    assert(!book.cancelOrder(1));
    assert(book.depth(Side::Buy, 1)[0].orderCount == 1);
    assert(book.modifyOrder(2, 102, 3));
    assert(book.bestBid() == 102);
}

static void testListenerAndValidation() {
    OrderBook book;
    auto recorder = std::make_shared<TradeRecorder>();
    book.addListener(recorder);
    book.addLimitOrder(1, Side::Sell, 50, 1);
    book.addLimitOrder(2, Side::Buy, 60, 1);
    assert(recorder->trades().size() == 1 && recorder->trades()[0].price == 50);

    bool threw = false;
    try { book.addLimitOrder(3, Side::Buy, 10, 0); } catch (const std::invalid_argument&) { threw = true; }
    assert(threw);
}

static void benchmark() {
    OrderBook book;
    std::mt19937_64 rng(42);
    std::uniform_int_distribution<Price> price(950, 1050);
    std::uniform_int_distribution<Quantity> qty(1, 100);
    constexpr int N = 500'000;

    auto start = std::chrono::steady_clock::now();
    std::size_t trades = 0;
    for (OrderId id = 1; id <= N; ++id)
        trades += book.addLimitOrder(id, id % 2 ? Side::Buy : Side::Sell, price(rng), qty(rng)).size();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  std::chrono::steady_clock::now() - start).count();
    std::cout << "benchmark: " << N << " orders, " << trades << " trades in " << ms << " ms\n";
}

int main() {
    testRestingAndBestPrices();
    testFullAndPartialFill();
    testPriceTimePriority();
    testMarketOrderDoesNotRest();
    testCancelAndModify();
    testListenerAndValidation();
    std::cout << "All OrderBook tests passed\n";
    benchmark();
    return 0;
}
