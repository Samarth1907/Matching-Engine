#include "engine/matching.hpp"

#include <stdexcept>

// TODO: implement executeTrade and design OrderBook.
//
// Requirements (see the problem statement PDF for the full rules):
//   * Match the incoming order against the opposite side of `book`, best
//     price first, for as long as the order can still trade.
//   * Apply the proportional-sharing rule when a price level cannot be
//     fully consumed.
//   * Update `book` in place: remove fully filled resting orders, reduce
//     partially filled ones, and rest any unfilled part of `order`.
//   * Return the trades produced, in the order required by the statement.
//
// Quantities are at most 1e9, so (quantity * quantity) fits in int64_t.

std::vector<Trade> executeTrade(Order order, OrderBook& book) {
    (void)order;
    (void)book;
    throw std::logic_error("executeTrade is not implemented");
}
