#include <gtest/gtest.h>
#include "order_book.hpp"

namespace {
Order make(OrderId id, Side side, Price price, Quantity quantity) {
    return {id, side, OrderType::Limit, price, quantity};
}
}  // namespace

TEST(MarketOrderTest, SweepsAndDiscardsTheRemainder) {
    OrderBook book;
    book.addLimit(make(1, Side::Sell, 10300, 5));
    book.addLimit(make(2, Side::Sell, 10900, 5));
    const auto trades = book.addMarket(make(3, Side::Buy, 0, 12));

    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[1].price, 10900);
    EXPECT_FALSE(book.bestAsk().has_value());
    EXPECT_FALSE(book.bestBid().has_value());
}

TEST(CancelTest, RemovesAnOrderFromTheMiddle) {
    OrderBook book;
    book.addLimit(make(1, Side::Buy, 10000, 5));
    book.addLimit(make(2, Side::Buy, 10000, 5));
    book.addLimit(make(3, Side::Buy, 10000, 5));

    EXPECT_TRUE(book.cancel(2));
    const auto orders = book.ordersAt(Side::Buy, 10000);
    ASSERT_EQ(orders.size(), 2u);
    EXPECT_EQ(orders.front().id, 1u);
    EXPECT_EQ(orders.back().id, 3u);
}

TEST(CancelTest, RemovesAnEmptyPriceLevel) {
    OrderBook book;
    book.addLimit(make(1, Side::Sell, 10300, 5));
    EXPECT_TRUE(book.cancel(1));
    EXPECT_FALSE(book.bestAsk().has_value());
    EXPECT_FALSE(book.cancel(1));
}

TEST(CancelTest, FilledOrderCannotBeCancelled) {
    OrderBook book;
    book.addLimit(make(1, Side::Sell, 10300, 5));
    book.addLimit(make(2, Side::Buy, 10300, 5));
    EXPECT_FALSE(book.cancel(1));
    EXPECT_FALSE(book.cancel(2));
}
