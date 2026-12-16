#pragma once

#include <cstdint>
#include <string>

// One execution between a buy order and a sell order.
struct Trade {
    std::string buyOrderId;
    std::string sellOrderId;
    int64_t price;
    int64_t quantity;

    bool operator==(const Trade& o) const {
        return buyOrderId == o.buyOrderId && sellOrderId == o.sellOrderId &&
               price == o.price && quantity == o.quantity;
    }
};
