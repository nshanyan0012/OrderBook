// Interactive command-line front end for the order book.
//
// Commands:
//   BUY  <id> <price> <qty>      limit buy
//   SELL <id> <price> <qty>      limit sell
//   MBUY <id> <qty>              market buy
//   MSELL <id> <qty>             market sell
//   CANCEL <id>
//   MODIFY <id> <price> <qty>
//   BOOK [levels]                print market depth
//   QUIT

#include "OrderBook.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace {

void printBook(const ob::OrderBook& book, std::size_t levels) {
    auto asks = book.depth(ob::Side::Sell, levels);
    auto bids = book.depth(ob::Side::Buy, levels);

    std::cout << "---------- ASKS ----------\n";
    for (auto it = asks.rbegin(); it != asks.rend(); ++it)
        std::cout << std::setw(10) << it->price << std::setw(10) << it->totalQty
                  << "  (" << it->orderCount << " orders)\n";
    std::cout << "---------- BIDS ----------\n";
    for (const auto& l : bids)
        std::cout << std::setw(10) << l.price << std::setw(10) << l.totalQty
                  << "  (" << l.orderCount << " orders)\n";
    if (auto s = book.spread()) std::cout << "spread: " << *s << '\n';
}

} // namespace

int main() {
    ob::OrderBook book;
    book.addListener(std::make_shared<ob::ConsoleTradeLogger>());

    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string cmd;
        if (!(in >> cmd)) continue;

        try {
            ob::OrderId id{};
            ob::Price price{};
            ob::Quantity qty{};

            if (cmd == "BUY" || cmd == "SELL") {
                if (!(in >> id >> price >> qty)) throw std::invalid_argument("usage: BUY|SELL <id> <price> <qty>");
                book.addLimitOrder(id, cmd == "BUY" ? ob::Side::Buy : ob::Side::Sell, price, qty);
            } else if (cmd == "MBUY" || cmd == "MSELL") {
                if (!(in >> id >> qty)) throw std::invalid_argument("usage: MBUY|MSELL <id> <qty>");
                book.addMarketOrder(id, cmd == "MBUY" ? ob::Side::Buy : ob::Side::Sell, qty);
            } else if (cmd == "CANCEL") {
                if (!(in >> id)) throw std::invalid_argument("usage: CANCEL <id>");
                std::cout << (book.cancelOrder(id) ? "cancelled\n" : "order not found\n");
            } else if (cmd == "MODIFY") {
                if (!(in >> id >> price >> qty)) throw std::invalid_argument("usage: MODIFY <id> <price> <qty>");
                std::cout << (book.modifyOrder(id, price, qty) ? "modified\n" : "order not found\n");
            } else if (cmd == "BOOK") {
                std::size_t levels = 5;
                in >> levels;
                printBook(book, levels);
            } else if (cmd == "QUIT") {
                break;
            } else {
                std::cout << "unknown command\n";
            }
        } catch (const std::exception& e) {
            std::cout << "error: " << e.what() << '\n';
        }
    }
    return 0;
}
