#pragma once
#include <algorithm>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <memory_resource>
#include <optional>
#include <unordered_map>
#include <vector>

#include "order.hpp"

class OrderBook {
public:
    // Book nodes are allocated from `memory`: the normal heap, or a pool.
    explicit OrderBook(std::pmr::memory_resource* memory = std::pmr::new_delete_resource())
        : bids_(memory), asks_(memory), index_(memory) {}

    // Quantity still waiting for one order, if it is in the book.
    std::optional<Quantity> remaining(OrderId id) const {
        const auto found = index_.find(id);
        if (found == index_.end()) return std::nullopt;
        return found->second.position->quantity;
    }

    // Total quantity waiting on one side. Walks the whole side: for tests.
    std::uint64_t totalQuantity(Side side) const {
        return side == Side::Buy ? total(bids_) : total(asks_);
    }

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
    using Queue = std::pmr::list<Order>;

    // Where a waiting order lives, so cancel never has to search for it.
    struct Location {
        Side side;
        Price price;
        Queue::iterator position;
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
        return {it->second.begin(), it->second.end()};
    }

    template <typename Levels>
    static std::uint64_t total(const Levels& levels) {
        std::uint64_t sum = 0;
        for (const auto& level : levels) {
            for (const Order& order : level.second) sum += order.quantity;
        }
        return sum;
    }

    std::pmr::map<Price, Queue, std::greater<Price>> bids_;  // highest first
    std::pmr::map<Price, Queue> asks_;                       // lowest first
    std::pmr::unordered_map<OrderId, Location> index_;                  // waiting orders by ID
};
