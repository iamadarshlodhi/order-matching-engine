#pragma once
#include <cstdint>

enum class Side { Buy, Sell };
enum class OrderType { Limit, Market };

using OrderId = std::uint64_t;
using Price = std::int64_t;  // in paise, so 101.50 is stored as 10150
using Quantity = std::uint32_t;

struct Order {
    OrderId id;
    Side side;
    OrderType type;
    Price price;        // ignored for market orders
    Quantity quantity;  // remaining quantity
};

struct Trade {
    OrderId buyId;
    OrderId sellId;
    Price price;
    Quantity quantity;
};
