#include "engine/order_book.hpp"

#include <stdexcept>

std::vector<Order> OrderBook::allOrders() const {
    throw std::logic_error("OrderBook::allOrders is not implemented");
}
