#include <gtest/gtest.h>
#include "order.hpp"

TEST(OrderTest, StoresItsFields) {
    const Order order{1, Side::Buy, OrderType::Limit, 10150, 5};

    EXPECT_EQ(order.id, 1u);
    EXPECT_EQ(order.side, Side::Buy);
    EXPECT_EQ(order.price, 10150);
    EXPECT_EQ(order.quantity, 5u);
}

