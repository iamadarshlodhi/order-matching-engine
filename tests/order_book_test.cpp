#include <gtest/gtest.h>
#include "order_book.hpp"

namespace {
Order limit(OrderId id, Side side, Price price, Quantity quantity = 10) {
    return {id, side, OrderType::Limit, price, quantity};
}
}  // namespace

TEST(OrderBookTest, EmptyBookHasNoBestPrices) {
    const OrderBook book;
    EXPECT_FALSE(book.bestBid().has_value());
    EXPECT_FALSE(book.bestAsk().has_value());
}

TEST(OrderBookTest, BestBidIsTheHighestPrice) {
    OrderBook book;
    book.addLimit(limit(1, Side::Buy, 10000));
    book.addLimit(limit(2, Side::Buy, 10200));
    book.addLimit(limit(3, Side::Buy, 10100));
    EXPECT_EQ(book.bestBid(), 10200);
}

TEST(OrderBookTest, BestAskIsTheLowestPrice) {
    OrderBook book;
    book.addLimit(limit(1, Side::Sell, 10500));
    book.addLimit(limit(2, Side::Sell, 10300));
    book.addLimit(limit(3, Side::Sell, 10400));
    EXPECT_EQ(book.bestAsk(), 10300);
}

TEST(OrderBookTest, SamePriceKeepsArrivalOrder) {
    OrderBook book;
    book.addLimit(limit(7, Side::Buy, 10000));
    book.addLimit(limit(3, Side::Buy, 10000));

    const auto orders = book.ordersAt(Side::Buy, 10000);
    ASSERT_EQ(orders.size(), 2u);
    EXPECT_EQ(orders.front().id, 7u);
    EXPECT_EQ(orders.back().id, 3u);
}
