// Playground: runs the problem-statement examples and prints the outcome.
//   make examples
#include <algorithm>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>

#include "engine/matching.hpp"

static std::string snapshotOf(const OrderBook& book) {
    std::map<int64_t, std::vector<Order>> bids, asks;
    for (const Order& o : book.allOrders()) {
        (o.side == Side::Buy ? bids : asks)[o.price].push_back(o);
    }
    std::ostringstream os;
    auto dump = [&](const char* name, std::map<int64_t, std::vector<Order>>& lv) {
        os << name << "{";
        bool firstLevel = true;
        for (auto& [price, vec] : lv) {
            std::sort(vec.begin(), vec.end(), [](const Order& a, const Order& b) {
                return a.timestamp != b.timestamp ? a.timestamp < b.timestamp : a.id < b.id;
            });
            if (!firstLevel) os << ";";
            firstLevel = false;
            os << price << ":[";
            for (size_t i = 0; i < vec.size(); ++i) {
                if (i > 0) os << ",";
                os << vec[i].id << "=" << vec[i].remaining;
            }
            os << "]";
        }
        os << "}";
    };
    dump("BUY", bids);
    os << " ";
    dump("SELL", asks);
    return os.str();
}

static void show(const char* title, const OrderBook& book, const std::vector<Trade>& trades) {
    std::cout << "== " << title << "\n";
    for (const Trade& t : trades)
        std::cout << "   trade: buy=" << t.buyOrderId << " sell=" << t.sellOrderId
                  << " price=" << t.price << " qty=" << t.quantity << "\n";
    if (trades.empty()) std::cout << "   (no trades)\n";
    std::cout << "   book : " << snapshotOf(book) << "\n\n";
}

int main() {
    {   // Example 1
        OrderBook book;
        executeTrade(Order("A", Side::Sell, 100, 5, 1), book);
        executeTrade(Order("B", Side::Sell, 100, 3, 2), book);
        executeTrade(Order("C", Side::Sell, 100, 3, 3), book);
        auto trades = executeTrade(Order("X", Side::Buy, 101, 7, 4), book);
        show("Example 1: proportional split (expect A=4, B=2, C=1)", book, trades);
    }
    {   // Example 2
        OrderBook book;
        executeTrade(Order("A", Side::Sell, 100, 5, 1), book);
        executeTrade(Order("B", Side::Sell, 100, 3, 2), book);
        executeTrade(Order("C", Side::Sell, 100, 3, 3), book);
        executeTrade(Order("D", Side::Sell, 101, 10, 4), book);
        executeTrade(Order("E", Side::Sell, 103, 4, 5), book);
        auto trades = executeTrade(Order("X", Side::Buy, 102, 30, 6), book);
        show("Example 2: multi-level sweep, 9 shares rest at 102", book, trades);
    }
}
