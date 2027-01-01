#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory_resource>
#include <random>
#include <string>
#include <vector>

#include "order_book.hpp"

namespace {
using Clock = std::chrono::steady_clock;

struct Action {
    int kind;  // 0 = limit, 1 = market, 2 = cancel
    Order order;
};

// Built before timing, so random number generation is not measured.
std::vector<Action> makeActions(std::size_t count) {
    std::mt19937 random(42);
    std::uniform_int_distribution<int> mix(0, 9), price(9900, 10100), size(1, 100), coin(0, 1);
    std::vector<Action> actions;
    actions.reserve(count);
    OrderId nextId = 1;
    for (std::size_t i = 0; i < count; ++i) {
        const int roll = mix(random);
        if (roll < 2 && nextId > 1) {  // 20% cancels of a recent order
            const OrderId back = random() % std::min<OrderId>(nextId - 1, 1000);
            actions.push_back({2, {nextId - 1 - back, Side::Buy, OrderType::Limit, 0, 0}});
        } else {
            const Side side = coin(random) ? Side::Buy : Side::Sell;
            actions.push_back({roll == 2 ? 1 : 0,
                               {nextId++, side, OrderType::Limit, price(random),
                                static_cast<Quantity>(size(random))}});
        }
    }
    return actions;
}

std::size_t apply(OrderBook& book, const Action& action) {
    if (action.kind == 2) return book.cancel(action.order.id) ? 1 : 0;
    if (action.kind == 1) return book.addMarket(action.order).size();
    return book.addLimit(action.order).size();
}
}  // namespace

int main(int argc, char* argv[]) {
    const bool usePool = argc > 1 && std::string(argv[1]) == "pool";
    const auto actions = makeActions(1'000'000);
    std::size_t checksum = 0;  // printed, so the work cannot be optimised away

    double seconds = 0;
    {
        std::pmr::unsynchronized_pool_resource pool;
        OrderBook book(usePool ? &pool : std::pmr::new_delete_resource());
        const auto start = Clock::now();
        for (const Action& action : actions) checksum += apply(book, action);
        seconds = std::chrono::duration<double>(Clock::now() - start).count();
    }

    // Separate run for latency, because reading the clock slows each order.
    std::vector<long long> latency;
    latency.reserve(actions.size());
    {
        std::pmr::unsynchronized_pool_resource pool;
        OrderBook book(usePool ? &pool : std::pmr::new_delete_resource());
        for (const Action& action : actions) {
            const auto start = Clock::now();
            checksum += apply(book, action);
            latency.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                  Clock::now() - start).count());
        }
    }
    std::sort(latency.begin(), latency.end());

    std::printf("memory=%s orders/s=%.0f p50=%lldns p99=%lldns checksum=%zu\n",
                usePool ? "pool" : "heap", actions.size() / seconds,
                latency[latency.size() / 2], latency[latency.size() * 99 / 100], checksum);
}
