//
// Created by evrard.mathieu on 22/04/2026.
//

#include "../include/OrderBookMap.h"
#include <algorithm>
#include <limits>

void OrderBookMap::addOrder(const Order& order) {
    // Try to match first
    if (matchOrder(order)) {
        return;  // Order fully matched
    }

    // Add remaining quantity to order book
    if (order.side == Side::Buy) {
        bids_[order.price].push_back(order);
    } else {
        asks_[order.price].push_back(order);
    }
}

bool OrderBookMap::matchOrder(const Order& incomingOrder) {
    int remainingQty = incomingOrder.quantity;

    if (incomingOrder.side == Side::Buy) {
        // Match against asks (sell orders)
        while (remainingQty > 0 && !asks_.empty()) {
            // Find best ask (lowest price)
            auto bestAskIt = std::min_element(
                asks_.begin(), asks_.end(),
                [](const auto& a, const auto& b) { return a.first < b.first; }
            );

            if (bestAskIt == asks_.end() || bestAskIt->first > incomingOrder.price) {
                break;  // No matching price
            }

            auto& askOrders = bestAskIt->second;
            while (!askOrders.empty() && remainingQty > 0) {
                Order& bestAsk = askOrders.back();
                int tradedQty = std::min(remainingQty, bestAsk.quantity);

                remainingQty -= tradedQty;
                bestAsk.quantity -= tradedQty;

                if (bestAsk.quantity == 0) {
                    askOrders.pop_back();
                }
            }

            if (askOrders.empty()) {
                asks_.erase(bestAskIt);
            }
        }
    } else {
        // Match against bids (buy orders)
        while (remainingQty > 0 && !bids_.empty()) {
            // Find best bid (highest price)
            auto bestBidIt = std::max_element(
                bids_.begin(), bids_.end(),
                [](const auto& a, const auto& b) { return a.first < b.first; }
            );

            if (bestBidIt == bids_.end() || bestBidIt->first < incomingOrder.price) {
                break;  // No matching price
            }

            auto& bidOrders = bestBidIt->second;
            while (!bidOrders.empty() && remainingQty > 0) {
                Order& bestBid = bidOrders.back();
                int tradedQty = std::min(remainingQty, bestBid.quantity);

                remainingQty -= tradedQty;
                bestBid.quantity -= tradedQty;

                if (bestBid.quantity == 0) {
                    bidOrders.pop_back();
                }
            }

            if (bidOrders.empty()) {
                bids_.erase(bestBidIt);
            }
        }
    }

    // Return true if order was fully matched
    return remainingQty == 0;
}

void OrderBookMap::removeOrder(long long id) {
    // Remove from bids
    for (auto& [price, orders] : bids_) {
        auto it = std::find_if(orders.begin(), orders.end(),
                               [id](const Order& o) { return o.id == id; });
        if (it != orders.end()) {
            orders.erase(it);
            return;
        }
    }

    // Remove from asks
    for (auto& [price, orders] : asks_) {
        auto it = std::find_if(orders.begin(), orders.end(),
                               [id](const Order& o) { return o.id == id; });
        if (it != orders.end()) {
            orders.erase(it);
            return;
        }
    }
}

double OrderBookMap::getBestBid() const {
    if (bids_.empty()) return 0.0;

    double bestPrice = 0.0;
    for (const auto& [price, orders] : bids_) {
        if (price > bestPrice) {
            bestPrice = price;
        }
    }
    return bestPrice;
}

double OrderBookMap::getBestAsk() const {
    if (asks_.empty()) return 0.0;

    double bestPrice = std::numeric_limits<double>::max();
    for (const auto& [price, orders] : asks_) {
        if (price < bestPrice) {
            bestPrice = price;
        }
    }
    return bestPrice == std::numeric_limits<double>::max() ? 0.0 : bestPrice;
}

double OrderBookMap::getBestBidPrice() const {
    if (bids_.empty()) return 0.0;

    double bestPrice = 0.0;
    for (const auto& [price, orders] : bids_) {
        if (!orders.empty() && price > bestPrice) {
            bestPrice = price;
        }
    }
    return bestPrice;
}

double OrderBookMap::getBestAskPrice() const {
    if (asks_.empty()) return 0.0;

    double bestPrice = std::numeric_limits<double>::max();
    for (const auto& [price, orders] : asks_) {
        if (!orders.empty() && price < bestPrice) {
            bestPrice = price;
        }
    }
    return bestPrice == std::numeric_limits<double>::max() ? 0.0 : bestPrice;
}

int OrderBookMap::getTotalBidsCount() const {
    int count = 0;
    for (const auto& [price, orders] : bids_) {
        count += orders.size();
    }
    return count;
}

int OrderBookMap::getTotalAsksCount() const {
    int count = 0;
    for (const auto& [price, orders] : asks_) {
        count += orders.size();
    }
    return count;
}
