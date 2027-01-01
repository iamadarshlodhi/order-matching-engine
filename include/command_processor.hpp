#pragma once
#include <limits>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

#include "order_book.hpp"

// Commands (prices are in paise):
//   BUY  <id> <quantity> <price | MARKET>
//   SELL <id> <quantity> <price | MARKET>
//   CANCEL <id>
class CommandProcessor {
public:
    // Runs one line and returns the text to print (empty if nothing to report).
    std::string process(const std::string& line) {
        std::istringstream in(line);
        std::vector<std::string> words;
        for (std::string word; in >> word;) words.push_back(word);

        if (words.empty() || words[0][0] == '#') return "";
        if (words[0] == "CANCEL") return cancel(words);
        if (words[0] == "BUY") return submit(Side::Buy, words);
        if (words[0] == "SELL") return submit(Side::Sell, words);
        return "ERROR unknown command\n";
    }

private:
    // Accepts digits only, and a value from 1 to max.
    static bool parse(const std::string& text, std::uint64_t max, std::uint64_t& out) {
        if (text.empty()) return false;
        std::uint64_t value = 0;
        for (const char c : text) {
            if (c < '0' || c > '9') return false;
            const std::uint64_t digit = c - '0';
            if (value > (max - digit) / 10) return false;  // would exceed max
            value = value * 10 + digit;
        }
        out = value;
        return value > 0;
    }

    std::string cancel(const std::vector<std::string>& words) {
        std::uint64_t id = 0;
        if (words.size() != 2 ||
            !parse(words[1], std::numeric_limits<OrderId>::max(), id)) {
            return "ERROR usage: CANCEL <id>\n";
        }
        if (!book_.cancel(id)) return "ERROR no waiting order " + words[1] + "\n";
        return "CANCELLED " + words[1] + "\n";
    }

    std::string submit(Side side, const std::vector<std::string>& words) {
        if (words.size() != 4) return "ERROR usage: BUY|SELL <id> <quantity> <price|MARKET>\n";

        std::uint64_t id = 0, quantity = 0, price = 0;
        if (!parse(words[1], std::numeric_limits<OrderId>::max(), id)) return "ERROR bad id\n";
        if (!parse(words[2], std::numeric_limits<Quantity>::max(), quantity)) {
            return "ERROR bad quantity\n";
        }
        const bool isMarket = words[3] == "MARKET";
        if (!isMarket && !parse(words[3], std::numeric_limits<Price>::max(), price)) {
            return "ERROR bad price\n";
        }
        // IDs are never reused, even after an order is filled or cancelled.
        if (!usedIds_.insert(id).second) return "ERROR duplicate id " + words[1] + "\n";

        const Order order{id, side, isMarket ? OrderType::Market : OrderType::Limit,
                          static_cast<Price>(price), static_cast<Quantity>(quantity)};
        const auto trades = isMarket ? book_.addMarket(order) : book_.addLimit(order);

        std::ostringstream out;
        for (const Trade& trade : trades) {
            out << "TRADE buy=" << trade.buyId << " sell=" << trade.sellId
                << " price=" << trade.price << " qty=" << trade.quantity << '\n';
        }
        return out.str();
    }

    OrderBook book_;
    std::unordered_set<OrderId> usedIds_;
};
