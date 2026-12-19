#include "OrderBook.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace ob {

void Order::fill(Quantity qty) {
    if (qty > remainingQty_) throw std::logic_error("fill exceeds remaining quantity");
    remainingQty_ -= qty;
}

void OrderBook::addListener(std::shared_ptr<TradeListener> listener) {
    if (listener) listeners_.push_back(std::move(listener));
}

void OrderBook::notify(const Trade& trade) {
    for (const auto& l : listeners_) l->onTrade(trade);
}

std::vector<Trade> OrderBook::addLimitOrder(OrderId id, Side side, Price price, Quantity qty) {
    if (qty == 0)   throw std::invalid_argument("quantity must be positive");
    if (price <= 0) throw std::invalid_argument("price must be positive");
    return process(Order(id, side, OrderType::Limit, price, qty, ++clock_));
}

std::vector<Trade> OrderBook::addMarketOrder(OrderId id, Side side, Quantity qty) {
    if (qty == 0) throw std::invalid_argument("quantity must be positive");
    return process(Order(id, side, OrderType::Market, 0, qty, ++clock_));
}

std::vector<Trade> OrderBook::process(Order order) {
    if (contains(order.id())) throw std::invalid_argument("duplicate order id");

    std::vector<Trade> trades;
    if (order.side() == Side::Buy) matchAgainst(asks_, order, trades);
    else                           matchAgainst(bids_, order, trades);

    if (!order.isFilled() && order.type() == OrderType::Limit) rest(order);
    return trades;
}

template <typename BookSide>
void OrderBook::matchAgainst(BookSide& opposite, Order& incoming, std::vector<Trade>& trades) {
    auto crosses = [&](Price levelPrice) {
        if (incoming.type() == OrderType::Market) return true;
        return incoming.side() == Side::Buy ? levelPrice <= incoming.price()
                                            : levelPrice >= incoming.price();
    };

    while (!incoming.isFilled() && !opposite.empty()) {
        auto levelIt = opposite.begin();          // best price on the opposite side
        if (!crosses(levelIt->first)) break;

        Level& level = levelIt->second;
        while (!incoming.isFilled() && !level.empty()) {
            Order& resting = level.front();       // oldest order at this price (time priority)
            const Quantity qty = std::min(incoming.remainingQty(), resting.remainingQty());
            incoming.fill(qty);
            resting.fill(qty);

            Trade t{incoming.side() == Side::Buy ? incoming.id() : resting.id(),
                    incoming.side() == Side::Buy ? resting.id()  : incoming.id(),
                    resting.price(), qty};
            trades.push_back(t);
            notify(t);

            if (resting.isFilled()) {
                index_.erase(resting.id());
                level.pop_front();
            }
        }
        if (level.empty()) opposite.erase(levelIt);
    }
}

void OrderBook::rest(const Order& order) {
    if (order.side() == Side::Buy) {
        auto& level = bids_[order.price()];
        level.push_back(order);
        index_[order.id()] = Location{Side::Buy, order.price(), std::prev(level.end())};
    } else {
        auto& level = asks_[order.price()];
        level.push_back(order);
        index_[order.id()] = Location{Side::Sell, order.price(), std::prev(level.end())};
    }
}

bool OrderBook::cancelOrder(OrderId id) {
    auto found = index_.find(id);
    if (found == index_.end()) return false;

    const Location loc = found->second;
    auto eraseFrom = [&](auto& book) {
        auto levelIt = book.find(loc.price);
        levelIt->second.erase(loc.it);
        if (levelIt->second.empty()) book.erase(levelIt);
    };
    if (loc.side == Side::Buy) eraseFrom(bids_);
    else                       eraseFrom(asks_);

    index_.erase(found);
    return true;
}

bool OrderBook::modifyOrder(OrderId id, Price newPrice, Quantity newQty) {
    auto found = index_.find(id);
    if (found == index_.end()) return false;
    const Side side = found->second.side;
    cancelOrder(id);
    addLimitOrder(id, side, newPrice, newQty);
    return true;
}

std::optional<Price> OrderBook::bestBid() const {
    if (bids_.empty()) return std::nullopt;
    return bids_.begin()->first;
}

std::optional<Price> OrderBook::bestAsk() const {
    if (asks_.empty()) return std::nullopt;
    return asks_.begin()->first;
}

std::optional<Price> OrderBook::spread() const {
    auto b = bestBid();
    auto a = bestAsk();
    if (!b || !a) return std::nullopt;
    return *a - *b;
}

std::vector<LevelInfo> OrderBook::depth(Side side, std::size_t levels) const {
    std::vector<LevelInfo> out;
    auto collect = [&](const auto& book) {
        for (auto it = book.begin(); it != book.end() && out.size() < levels; ++it) {
            const Quantity total = std::accumulate(
                it->second.begin(), it->second.end(), Quantity{0},
                [](Quantity sum, const Order& o) { return sum + o.remainingQty(); });
            out.push_back({it->first, total, it->second.size()});
        }
    };
    if (side == Side::Buy) collect(bids_);
    else                   collect(asks_);
    return out;
}

} // namespace ob
