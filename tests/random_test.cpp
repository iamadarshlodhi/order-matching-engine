#include <gtest/gtest.h>
#include <random>
#include "order_book.hpp"

// Thousands of random actions. After each one the book must not be crossed,
// and every unit of quantity must be accounted for.
TEST(RandomTest, BookStaysValidAndQuantitiesAddUp) {
    std::mt19937 random(12345);
    std::uniform_int_distribution<int> action(0, 9), price(9900, 10100), size(1, 100), coin(0, 1);

    OrderBook book;
    std::uint64_t submitted = 0, traded = 0, cancelled = 0, discarded = 0;
    OrderId nextId = 1;

    for (int step = 0; step < 20000; ++step) {
        const int kind = action(random);
        if (kind < 2 && nextId > 1) {
            std::uniform_int_distribution<OrderId> pick(1, nextId - 1);
            const OrderId id = pick(random);
            const auto left = book.remaining(id);
            ASSERT_EQ(book.cancel(id), left.has_value());
            if (left) cancelled += *left;
        } else {
            const Side side = coin(random) ? Side::Buy : Side::Sell;
            const Order order{nextId++, side, OrderType::Limit, price(random),
                              static_cast<Quantity>(size(random))};
            const bool market = kind == 2;
            const auto trades = market ? book.addMarket(order) : book.addLimit(order);

            std::uint64_t filled = 0;
            for (const Trade& trade : trades) filled += trade.quantity;
            submitted += order.quantity;
            traded += filled;
            if (market) discarded += order.quantity - filled;
        }

        const auto bid = book.bestBid();
        const auto ask = book.bestAsk();
        if (bid && ask) ASSERT_TRUE(*bid < *ask);

        // Each trade uses up the quantity of two orders.
        const std::uint64_t waiting =
            book.totalQuantity(Side::Buy) + book.totalQuantity(Side::Sell);
        ASSERT_EQ(submitted, 2 * traded + waiting + cancelled + discarded);
    }
}
