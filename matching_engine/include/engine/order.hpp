#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>

#include "engine/side.hpp"

// A limit order.
//   quantity   original size, never changes.
//   remaining  unfilled part; starts equal to quantity.
//   timestamp  sequence number: smaller means the order arrived earlier.
struct Order {
    std::string id;
    Side side;
    int64_t price;
    int64_t quantity;
    int64_t timestamp;
    int64_t remaining;

    Order(std::string id_, Side side_, int64_t price_, int64_t quantity_, int64_t timestamp_)
        : id(std::move(id_)), side(side_), price(price_), quantity(quantity_),
          timestamp(timestamp_), remaining(quantity_) {
        if (price_ <= 0 || quantity_ <= 0)
            throw std::invalid_argument("price and quantity must be positive");
    }
};
