#pragma once
#include <algorithm>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

#include "order.hpp"

class OrderBook {
public:
    // Matches the order against the other side, then rests what is left.
    std::vector<Trade> addLimit(Order order) {
        order.type = OrderType::Limit;
        std::vector<Trade> trades;
        if (order.side == Side::Buy) {
            match(order, asks_, trades);
            if (order.quantity > 0) rest(order, bids_);
        } else {
            match(order, bids_, trades);
            if (order.quantity > 0) rest(order, asks_);
        }
        return trades;
    }

    // Takes whatever is available. Any unfilled quantity is discarded.
    std::vector<Trade> addMarket(Order order) {
        order.type = OrderType::Market;
        std::vector<Trade> trades;
        if (order.side == Side::Buy) {
            match(order, asks_, trades);
        } else {
            match(order, bids_, trades);
        }
        return trades;
    }

    // Removes a waiting order. Returns false if it is not in the book.
    bool cancel(OrderId id) {
        const auto found = index_.find(id);
        if (found == index_.end()) return false;

        const Location location = found->second;
        if (location.side == Side::Buy) {
            erase(location, bids_);
        } else {
            erase(location, asks_);
        }
        index_.erase(found);
        return true;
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
    // Where a waiting order lives, so cancel never has to search for it.
    struct Location {
        Side side;
        Price price;
        std::list<Order>::iterator position;
    };

    static bool crosses(const Order& incoming, Price restingPrice) {
        if (incoming.type == OrderType::Market) return true;
        return incoming.side == Side::Buy ? incoming.price >= restingPrice
                                          : incoming.price <= restingPrice;
    }

    template <typename Levels>
    void rest(const Order& order, Levels& levels) {
        auto& queue = levels[order.price];
        queue.push_back(order);
        index_[order.id] = {order.side, order.price, std::prev(queue.end())};
    }

    template <typename Levels>
    static void erase(const Location& location, Levels& levels) {
        const auto level = levels.find(location.price);
        level->second.erase(location.position);
        if (level->second.empty()) levels.erase(level);
    }

    template <typename Levels>
    void match(Order& incoming, Levels& levels, std::vector<Trade>& trades) {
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

            if (resting.quantity == 0) {
                index_.erase(resting.id);  // must happen before pop_front
                queue.pop_front();
            }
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
    std::unordered_map<OrderId, Location> index_;                  // waiting orders by ID
};