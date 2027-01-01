#include <gtest/gtest.h>
#include "order_book.hpp"

namespace {
Order buy(OrderId id, Price price, Quantity quantity) {
    return {id, Side::Buy, OrderType::Limit, price, quantity};
}
Order sell(OrderId id, Price price, Quantity quantity) {
    return {id, Side::Sell, OrderType::Limit, price, quantity};
}
}  // namespace

TEST(MatchingTest, TradesAtTheRestingPrice) {
    OrderBook book;
    book.addLimit(sell(1, 10300, 5));
    const auto trades = book.addLimit(buy(2, 10500, 5));

    ASSERT_EQ(trades.size(), 1u);
    EXPECT_EQ(trades[0].buyId, 2u);
    EXPECT_EQ(trades[0].sellId, 1u);
    EXPECT_EQ(trades[0].price, 10300);
    EXPECT_EQ(trades[0].quantity, 5u);
    EXPECT_FALSE(book.bestBid().has_value());
    EXPECT_FALSE(book.bestAsk().has_value());
}

TEST(MatchingTest, NoTradeWhenPricesDoNotCross) {
    OrderBook book;
    book.addLimit(sell(1, 10300, 5));
    EXPECT_TRUE(book.addLimit(buy(2, 10200, 5)).empty());
    EXPECT_EQ(book.bestBid(), 10200);
    EXPECT_EQ(book.bestAsk(), 10300);
}

TEST(MatchingTest, OldestOrderFillsFirstAndKeepsTheRemainder) {
    OrderBook book;
    book.addLimit(sell(1, 10300, 5));
    book.addLimit(sell(2, 10300, 5));
    const auto trades = book.addLimit(buy(3, 10300, 7));

    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0].sellId, 1u);
    EXPECT_EQ(trades[0].quantity, 5u);
    EXPECT_EQ(trades[1].sellId, 2u);
    EXPECT_EQ(trades[1].quantity, 2u);
    EXPECT_EQ(book.ordersAt(Side::Sell, 10300).front().quantity, 3u);
}

TEST(MatchingTest, SweepsPriceLevelsAndRestsTheRest) {
    OrderBook book;
    book.addLimit(buy(1, 10100, 4));
    book.addLimit(buy(2, 10200, 4));
    book.addLimit(buy(3, 9900, 4));
    const auto trades = book.addLimit(sell(4, 10000, 10));

    ASSERT_EQ(trades.size(), 2u);
    EXPECT_EQ(trades[0].price, 10200);
    EXPECT_EQ(trades[1].price, 10100);
    EXPECT_EQ(book.bestAsk(), 10000);
    EXPECT_EQ(book.ordersAt(Side::Sell, 10000).front().quantity, 2u);
    EXPECT_EQ(book.bestBid(), 9900);
}
