#pragma once

#include "Order.hpp"

#include <iostream>
#include <vector>

namespace ob {

// Observer interface: the order book notifies listeners about every trade.
class TradeListener {
public:
    virtual ~TradeListener() = default;
    virtual void onTrade(const Trade& trade) = 0;
};

// Prints trades to an output stream.
class ConsoleTradeLogger final : public TradeListener {
public:
    explicit ConsoleTradeLogger(std::ostream& os = std::cout) : os_(os) {}
    void onTrade(const Trade& t) override {
        os_ << "TRADE buy#" << t.buyOrderId << " sell#" << t.sellOrderId
            << " " << t.quantity << " @ " << t.price << '\n';
    }
private:
    std::ostream& os_;
};

// Keeps trades in memory (used by tests and statistics).
class TradeRecorder final : public TradeListener {
public:
    void onTrade(const Trade& t) override { trades_.push_back(t); }
    const std::vector<Trade>& trades() const noexcept { return trades_; }
    void clear() { trades_.clear(); }
private:
    std::vector<Trade> trades_;
};

} // namespace ob
