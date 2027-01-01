#pragma once
#include <algorithm>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <vector>

#include "order.hpp"

class OrderBook {
public:
    // Matches the order against the other side, then rests what is left.
    std::vector<Trade> addLimit(Order order) {
        std::vector<Trade> trades;
        if (order.side == Side::Buy) {
            match(order, asks_, trades);
            if (order.quantity > 0) bids_[order.price].push_back(order);
        } else {
            match(order, bids_, trades);
            if (order.quantity > 0) asks_[order.price].push_back(order);
        }
        return trades;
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
    static bool crosses(const Order& incoming, Price restingPrice) {
        return incoming.side == Side::Buy ? incoming.price >= restingPrice
                                          : incoming.price <= restingPrice;
    }

    template <typename Levels>
    static void match(Order& incoming, Levels& levels, std::vector<Trade>& trades) {
        while (incoming.quantity > 0 && !levels.empty()) {
            const auto level = levels.begin();  // best price
            if (!crosses(incoming, level->first)) break;

            auto& queue = level->second;
            Order& resting = queue.front();  // oldest order
            const Quantity filled = std::min(incoming.quantity, resting.quantity);
            const bool isBuy = incoming.side == Side::Buy;

            trades.push_back({isBuy ? incoming.id : resting.id,
                              isBuy ? resting.id : incoming.id,
                              level->first, filled});
            incoming.quantity -= filled;
            resting.quantity -= filled;

            if (resting.quantity == 0) queue.pop_front();
            if (queue.empty()) levels.erase(level);
        }
    }

    template <typename Levels>
    static std::list<Order> find(const Levels& levels, Price price) {
        const auto it = levels.find(price);
        if (it == levels.end()) return {};
        return it->second;
    }

    std::map<Price, std::list<Order>, std::greater<Price>> bids_;  // highest first
    std::map<Price, std::list<Order>> asks_;                       // lowest first
};