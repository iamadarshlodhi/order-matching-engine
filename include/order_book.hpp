#pragma once
#include <functional>
#include <list>
#include <map>
#include <optional>

#include "order.hpp"

class OrderBook {
public:
    // Adds a limit order to the book. No matching yet.
    void addLimit(const Order& order) {
        if (order.side == Side::Buy) {
            bids_[order.price].push_back(order);
        } else {
            asks_[order.price].push_back(order);
        }
    }

    // Highest price a buyer is offering.
    std::optional<Price> bestBid() const {
        if (bids_.empty()) return std::nullopt;
        return bids_.begin()->first;
    }

    // Lowest price a seller is asking.
    std::optional<Price> bestAsk() const {
        if (asks_.empty()) return std::nullopt;
        return asks_.begin()->first;
    }

    // Orders waiting at one price, oldest first.
    std::list<Order> ordersAt(Side side, Price price) const {
        return side == Side::Buy ? find(bids_, price) : find(asks_, price);
    }

private:
    template <typename Levels>
    static std::list<Order> find(const Levels& levels, Price price) {
        const auto it = levels.find(price);
        if (it == levels.end()) return {};
        return it->second;
    }

    std::map<Price, std::list<Order>, std::greater<Price>> bids_;  // highest first
    std::map<Price, std::list<Order>> asks_;                       // lowest first
};