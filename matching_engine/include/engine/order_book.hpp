#pragma once

#include <vector>

#include "engine/order.hpp"

// Resting order book passed to executeTrade().
//
// Design and implement the internal representation and operations you need
// in order_book.hpp / order_book.cpp (or additional files under include/ and src/).
// Keep the default constructor and `allOrders()` intact so tests can inspect
// the resting orders remaining in the book.
class OrderBook {
public:
    // Copies of every order currently resting in the book (remaining > 0).
    std::vector<Order> allOrders() const;
};
