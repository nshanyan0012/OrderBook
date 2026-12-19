#pragma once

#include "Order.hpp"
#include "TradeListener.hpp"

#include <functional>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

namespace ob {

struct LevelInfo {
    Price    price;
    Quantity totalQty;
    std::size_t orderCount;
};

// Limit order book with price-time priority matching.
//  - Each price level is a FIFO queue (std::list) of orders.
//  - Bids are sorted high -> low, asks low -> high (std::map with comparators).
//  - An unordered_map from OrderId to a list iterator gives O(1) cancel lookup.
class OrderBook {
public:
    OrderBook() = default;
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;

    void addListener(std::shared_ptr<TradeListener> listener);

    // Returns the trades produced by this order. A limit order's unfilled
    // remainder rests in the book; a market order's remainder is discarded.
    std::vector<Trade> addLimitOrder(OrderId id, Side side, Price price, Quantity qty);
    std::vector<Trade> addMarketOrder(OrderId id, Side side, Quantity qty);

    bool cancelOrder(OrderId id);
    bool modifyOrder(OrderId id, Price newPrice, Quantity newQty); // loses time priority

    std::optional<Price> bestBid() const;
    std::optional<Price> bestAsk() const;
    std::optional<Price> spread() const;

    std::vector<LevelInfo> depth(Side side, std::size_t levels) const;
    std::size_t orderCount() const noexcept { return index_.size(); }
    bool contains(OrderId id) const { return index_.count(id) != 0; }

private:
    using Level = std::list<Order>;
    using BidMap = std::map<Price, Level, std::greater<Price>>;
    using AskMap = std::map<Price, Level, std::less<Price>>;

    struct Location {
        Side side;
        Price price;
        Level::iterator it;
    };

    template <typename BookSide>
    void matchAgainst(BookSide& opposite, Order& incoming, std::vector<Trade>& trades);

    std::vector<Trade> process(Order order);
    void rest(const Order& order);
    void notify(const Trade& trade);

    BidMap bids_;
    AskMap asks_;
    std::unordered_map<OrderId, Location> index_;
    std::vector<std::shared_ptr<TradeListener>> listeners_;
    std::uint64_t clock_ = 0;
};

} // namespace ob
