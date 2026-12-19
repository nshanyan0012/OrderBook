#pragma once

#include <cstdint>
#include <string>

namespace ob {

using OrderId  = std::uint64_t;
using Price    = std::int64_t;   // price in ticks (e.g. cents) – avoids floating-point errors
using Quantity = std::uint64_t;

enum class Side { Buy, Sell };
enum class OrderType { Limit, Market };

inline std::string toString(Side s) { return s == Side::Buy ? "BUY" : "SELL"; }

class Order {
public:
    Order(OrderId id, Side side, OrderType type, Price price, Quantity qty, std::uint64_t timestamp)
        : id_(id), side_(side), type_(type), price_(price),
          initialQty_(qty), remainingQty_(qty), timestamp_(timestamp) {}

    OrderId       id()           const noexcept { return id_; }
    Side          side()         const noexcept { return side_; }
    OrderType     type()         const noexcept { return type_; }
    Price         price()        const noexcept { return price_; }
    Quantity      initialQty()   const noexcept { return initialQty_; }
    Quantity      remainingQty() const noexcept { return remainingQty_; }
    std::uint64_t timestamp()    const noexcept { return timestamp_; }
    bool          isFilled()     const noexcept { return remainingQty_ == 0; }

    void fill(Quantity qty);

private:
    OrderId       id_;
    Side          side_;
    OrderType     type_;
    Price         price_;
    Quantity      initialQty_;
    Quantity      remainingQty_;
    std::uint64_t timestamp_;
};

struct Trade {
    OrderId  buyOrderId;
    OrderId  sellOrderId;
    Price    price;
    Quantity quantity;
};

} // namespace ob
