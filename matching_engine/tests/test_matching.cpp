#include <algorithm>
#include <map>
#include <optional>
#include <random>
#include <sstream>

#include "engine/matching.hpp"
#include "mini_test.hpp"

namespace {

int64_t g_clock = 0;
void resetClock() { g_clock = 0; }

Order mk(const std::string& id, Side s, int64_t price, int64_t qty, int64_t ts = -1) {
    if (ts < 0) ts = ++g_clock; else g_clock = std::max(g_clock, ts);
    return Order(id, s, price, qty, ts);
}
const Side B = Side::Buy;
const Side S = Side::Sell;

// Build a book by resting orders directly (non-crossing orders).
OrderBook bookWith(std::initializer_list<Order> orders) {
    OrderBook b;
    for (const Order& o : orders) executeTrade(o, b);
    return b;
}

std::string snapshotOf(const OrderBook& book) {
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

std::optional<int64_t> bestBidOf(const OrderBook& book) {
    std::optional<int64_t> best;
    for (const Order& o : book.allOrders()) {
        if (o.side == Side::Buy && (!best || o.price > *best)) best = o.price;
    }
    return best;
}

std::optional<int64_t> bestAskOf(const OrderBook& book) {
    std::optional<int64_t> best;
    for (const Order& o : book.allOrders()) {
        if (o.side == Side::Sell && (!best || o.price < *best)) best = o.price;
    }
    return best;
}

// "buyId|sellId|price|qty" per trade, joined with ' ' -- easy to compare.
std::string str(const std::vector<Trade>& ts) {
    std::string out;
    for (const Trade& t : ts) {
        if (!out.empty()) out += " ";
        out += t.buyOrderId + "|" + t.sellOrderId + "|" + std::to_string(t.price) + "|" +
               std::to_string(t.quantity);
    }
    return out;
}

}  // namespace

// ------------------------------------------------------------------ basics
TEST(no_match_rests_in_book) {
    resetClock();
    OrderBook book = bookWith({mk("S1", S, 105, 10)});
    auto trades = executeTrade(mk("B1", B, 100, 5), book);
    CHECK_EQ(str(trades), std::string(""));
    CHECK_EQ(snapshotOf(book), std::string("BUY{100:[B1=5]} SELL{105:[S1=10]}"));
}

TEST(empty_book_rests_order) {
    resetClock();
    OrderBook book;
    CHECK(executeTrade(mk("B1", B, 100, 5), book).empty());
    auto bb = bestBidOf(book);
    CHECK(bb.has_value());
    CHECK_EQ(*bb, (int64_t)100);
}

TEST(exact_match_single_order) {
    resetClock();
    OrderBook book = bookWith({mk("S1", S, 100, 10)});
    auto trades = executeTrade(mk("B1", B, 100, 10), book);
    CHECK_EQ(str(trades), std::string("B1|S1|100|10"));
    CHECK_EQ(snapshotOf(book), std::string("BUY{} SELL{}"));
}

TEST(trade_price_is_resting_price_buy) {
    resetClock();
    OrderBook book = bookWith({mk("S1", S, 100, 10)});
    auto trades = executeTrade(mk("B1", B, 105, 4), book);
    CHECK_EQ(str(trades), std::string("B1|S1|100|4"));
    CHECK_EQ(snapshotOf(book), std::string("BUY{} SELL{100:[S1=6]}"));
}

TEST(trade_price_is_resting_price_sell) {
    resetClock();
    OrderBook book = bookWith({mk("B1", B, 100, 10)});
    auto trades = executeTrade(mk("S1", S, 95, 4), book);
    CHECK_EQ(str(trades), std::string("B1|S1|100|4"));
    CHECK_EQ(snapshotOf(book), std::string("BUY{100:[B1=6]} SELL{}"));
}

TEST(boundary_prices_match_when_equal) {
    resetClock();
    OrderBook b1 = bookWith({mk("S1", S, 100, 3)});
    CHECK_EQ(executeTrade(mk("B1", B, 100, 3), b1).size(), (size_t)1);
    OrderBook b2 = bookWith({mk("B2", B, 100, 3)});
    CHECK_EQ(executeTrade(mk("S2", S, 100, 3), b2).size(), (size_t)1);
}

// -------------------------------------------------- proportional sharing
TEST(example_1_proportional_split_with_leftovers) {
    resetClock();
    OrderBook book = bookWith({mk("A", S, 100, 5), mk("B", S, 100, 3), mk("C", S, 100, 3)});
    auto trades = executeTrade(mk("X", B, 101, 7), book);
    CHECK_EQ(str(trades), std::string("X|A|100|4 X|B|100|2 X|C|100|1"));
    CHECK_EQ(snapshotOf(book), std::string("BUY{} SELL{100:[A=1,B=1,C=2]}"));
}

TEST(example_2_multi_level_and_remainder_rests) {
    resetClock();
    OrderBook book = bookWith({mk("A", S, 100, 5), mk("B", S, 100, 3), mk("C", S, 100, 3),
                               mk("D", S, 101, 10), mk("E", S, 103, 4)});
    auto trades = executeTrade(mk("X", B, 102, 30), book);
    CHECK_EQ(str(trades), std::string("X|A|100|5 X|B|100|3 X|C|100|3 X|D|101|10"));
    CHECK_EQ(snapshotOf(book), std::string("BUY{102:[X=9]} SELL{103:[E=4]}"));
}

TEST(example_3_sell_side_mirror) {
    resetClock();
    OrderBook book = bookWith({mk("A", B, 100, 5), mk("B", B, 100, 3), mk("C", B, 100, 3),
                               mk("D", B, 99, 10)});
    auto trades = executeTrade(mk("X", S, 98, 7), book);
    CHECK_EQ(str(trades), std::string("A|X|100|4 B|X|100|2 C|X|100|1"));
    CHECK_EQ(snapshotOf(book), std::string("BUY{99:[D=10];100:[A=1,B=1,C=2]} SELL{}"));
}

TEST(leftover_goes_to_largest_volume_first) {
    resetClock();
    // V = 10, R = 3: floors S3=1, S2=0, S1=0 -> sum 1, 2 leftover shares.
    OrderBook book = bookWith({mk("S1", S, 50, 1), mk("S2", S, 50, 3), mk("S3", S, 50, 6)});
    auto trades = executeTrade(mk("B", B, 50, 3), book);
    // S1 gets nothing -> no zero-quantity trade. Listed by resting timestamp.
    CHECK_EQ(str(trades), std::string("B|S2|50|1 B|S3|50|2"));
}

TEST(equal_volume_tie_goes_to_earlier_timestamp) {
    resetClock();
    OrderBook book = bookWith({mk("S1", S, 70, 4, 1), mk("S2", S, 70, 4, 2), mk("S3", S, 70, 4, 3)});
    auto trades = executeTrade(mk("B", B, 70, 2, 4), book);
    CHECK_EQ(str(trades), std::string("B|S1|70|1 B|S2|70|1"));
}

TEST(no_zero_quantity_trades) {
    resetClock();
    OrderBook book = bookWith({mk("S1", S, 10, 100), mk("S2", S, 10, 1)});
    auto trades = executeTrade(mk("B", B, 10, 1), book);
    int64_t total = 0;
    for (auto& t : trades) { CHECK(t.quantity > 0); total += t.quantity; }
    CHECK_EQ(total, (int64_t)1);
}

TEST(large_quantities_need_exact_integer_math) {
    resetClock();
    // V = 1,999,999,936 ; R = 999,999,998. floors: 499999983 + 500000014, 1 leftover
    // -> goes to the larger order (S2).
    OrderBook book = bookWith({mk("S1", S, 10, 999999937), mk("S2", S, 10, 999999999)});
    auto trades = executeTrade(mk("B", B, 10, 999999998), book);
    CHECK_EQ(str(trades), std::string("B|S1|10|499999983 B|S2|10|500000015"));
}

// ------------------------------------------------------ order priorities
TEST(best_price_first_buy) {
    resetClock();
    OrderBook book = bookWith({mk("S2", S, 102, 5), mk("S1", S, 100, 5)});
    auto trades = executeTrade(mk("B", B, 105, 7), book);
    CHECK_EQ(str(trades), std::string("B|S1|100|5 B|S2|102|2"));
}

TEST(best_price_first_sell) {
    resetClock();
    OrderBook book = bookWith({mk("B2", B, 98, 5), mk("B1", B, 100, 5)});
    auto trades = executeTrade(mk("S", S, 95, 7), book);
    CHECK_EQ(str(trades), std::string("B1|S|100|5 B2|S|98|2"));
}

TEST(stops_when_next_level_does_not_match) {
    resetClock();
    OrderBook book = bookWith({mk("S1", S, 100, 5), mk("S2", S, 110, 5)});
    auto trades = executeTrade(mk("B", B, 105, 20), book);
    CHECK_EQ(str(trades), std::string("B|S1|100|5"));
    CHECK_EQ(snapshotOf(book), std::string("BUY{105:[B=15]} SELL{110:[S2=5]}"));
}

TEST(incoming_larger_than_entire_book) {
    resetClock();
    OrderBook book = bookWith({mk("S1", S, 100, 5), mk("S2", S, 101, 5)});
    auto trades = executeTrade(mk("B", B, 200, 50), book);
    int64_t total = 0;
    for (auto& t : trades) total += t.quantity;
    CHECK_EQ(total, (int64_t)10);
    CHECK_EQ(snapshotOf(book), std::string("BUY{200:[B=40]} SELL{}"));
}

TEST(resting_remainder_goes_behind_older_orders) {
    resetClock();
    OrderBook book = bookWith({mk("B1", B, 100, 5)});
    executeTrade(mk("B2", B, 100, 5), book);
    CHECK_EQ(snapshotOf(book), std::string("BUY{100:[B1=5,B2=5]} SELL{}"));
}

TEST(sequence_of_orders) {
    resetClock();
    OrderBook book;
    CHECK(executeTrade(mk("S1", S, 101, 10), book).empty());
    CHECK(executeTrade(mk("S2", S, 100, 10), book).empty());
    auto t = executeTrade(mk("B1", B, 101, 15), book);
    CHECK_EQ(str(t), std::string("B1|S2|100|10 B1|S1|101|5"));
    CHECK_EQ(snapshotOf(book), std::string("BUY{} SELL{101:[S1=5]}"));
    CHECK(executeTrade(mk("S3", S, 99, 8), book).empty());
    CHECK_EQ(snapshotOf(book), std::string("BUY{} SELL{99:[S3=8];101:[S1=5]}"));
}

// ------------------------------------------------- randomized invariants
TEST(random_invariants) {
    for (int seed = 0; seed < 20; ++seed) {
        resetClock();
        std::mt19937 rng(seed);
        OrderBook book;
        for (int i = 0; i < 200; ++i) {
            Side side = (rng() % 2) ? B : S;
            Order o = mk("O" + std::to_string(i), side, 95 + rng() % 11, 1 + rng() % 40);

            std::map<std::string, int64_t> before;
            for (const Order& r : book.allOrders()) before[r.id] = r.remaining;

            auto trades = executeTrade(o, book);

            // book never stays crossed
            auto bb = bestBidOf(book), ba = bestAskOf(book);
            CHECK(!bb || !ba || *bb < *ba);

            std::map<std::string, int64_t> after;
            for (const Order& r : book.allOrders()) after[r.id] = r.remaining;

            int64_t traded = 0;
            std::map<std::string, int64_t> used;
            for (const Trade& t : trades) {
                CHECK(t.quantity > 0);
                traded += t.quantity;
                const std::string& other = side == B ? t.sellOrderId : t.buyOrderId;
                CHECK(before.count(other) == 1);
                used[other] += t.quantity;
            }
            CHECK_EQ(after.count(o.id) ? after[o.id] + traded : traded, o.quantity);
            for (auto& [id, rem] : before)
                CHECK_EQ(after.count(id) ? after[id] : (int64_t)0, rem - used[id]);
        }
    }
}
