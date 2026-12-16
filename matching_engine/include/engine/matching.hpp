#pragma once

#include <vector>

#include "engine/order.hpp"
#include "engine/order_book.hpp"
#include "engine/trade.hpp"

// Process one incoming order against the book (see the problem statement).
std::vector<Trade> executeTrade(Order order, OrderBook& book);
