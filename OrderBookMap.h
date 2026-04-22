//
// Created by evrard.mathieu on 22/04/2026.
//

#ifndef ORDERBOOK_ORDERBOOKMAP_H
#define ORDERBOOK_ORDERBOOKMAP_H

#include <unordered_map>
#include <vector>
#include <optional>
#include "OrderBook.h"

class OrderBookMap {
private:
    std::unordered_map<double, std::vector<Order>> bids_;
    std::unordered_map<double, std::vector<Order>> asks_;

    // Helper methods
    double getBestBidPrice() const;
    double getBestAskPrice() const;
    bool matchOrder(const Order& incomingOrder);

public:
    OrderBookMap() = default;

    void addOrder(const Order& order);
    void removeOrder(long long id);

    [[nodiscard]] double getBestBid() const;
    [[nodiscard]] double getBestAsk() const;
    [[nodiscard]] int getTotalBidsCount() const;
    [[nodiscard]] int getTotalAsksCount() const;
};

#endif //ORDERBOOK_ORDERBOOKMAP_H

