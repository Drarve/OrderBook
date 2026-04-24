//
// Created by evrard.mathieu on 22/04/2026.
//

#include "OrderBookMap.h"
#include <algorithm>
#include <limits>

// ─── matchOrder ────────────────────────────────────────────────────────────
// Modifie order.quantity en place. Retourne true si fully matched.

bool OrderBookMap::matchOrder(OrderM& order) {
    if (order.side == Side::Buy) {
        // Match contre les asks : on veut le prix le plus bas → begin()
        while (order.quantity > 0 && !asks_.empty()) {
            auto it = asks_.begin();                  // O(1) grâce à std::map
            if (it->first > order.price) break;       // plus de match possible

            auto& queue = it->second;
            while (!queue.empty() && order.quantity > 0) {
                OrderM& resting = queue.front();
                int traded = std::min(order.quantity, resting.quantity);
                order.quantity   -= traded;
                resting.quantity -= traded;
                if (resting.quantity == 0)
                    queue.erase(queue.begin());
            }
            if (queue.empty())
                asks_.erase(it);
        }
    } else {
        // Match contre les bids : on veut le prix le plus haut → rbegin()
        while (order.quantity > 0 && !bids_.empty()) {
            auto it = bids_.end();
            --it;                                     // O(1)
            if (it->first < order.price) break;

            auto& queue = it->second;
            while (!queue.empty() && order.quantity > 0) {
                OrderM& resting = queue.front();
                int traded = std::min(order.quantity, resting.quantity);
                order.quantity   -= traded;
                resting.quantity -= traded;
                if (resting.quantity == 0)
                    queue.erase(queue.begin());
            }
            if (queue.empty())
                bids_.erase(it);
        }
    }
    return order.quantity == 0;
}

// ─── addOrder ──────────────────────────────────────────────────────────────

void OrderBookMap::addOrder(const OrderM& order) {
    OrderM working = order;   // copie locale pour matchOrder

    if (matchOrder(working))
        return;   // fully matched

    // Insère le reliquat
    if (working.side == Side::Buy)
        bids_[working.price].push_back(working);
    else
        asks_[working.price].push_back(working);
}

// ─── removeOrder ───────────────────────────────────────────────────────────

void OrderBookMap::removeOrder(long long id) {
    auto erase_from = [&](auto& book) -> bool {
        for (auto& [price, orders] : book) {
            auto it = std::find_if(orders.begin(), orders.end(),
                                   [id](const OrderM& o) { return o.id == id; });
            if (it != orders.end()) {
                orders.erase(it);
                if (orders.empty())
                    book.erase(price);
                return true;
            }
        }
        return false;
    };

    if (!erase_from(bids_))
        erase_from(asks_);
}

// ─── accesseurs ────────────────────────────────────────────────────────────

double OrderBookMap::getBestBid() const {
    if (bids_.empty()) return 0.0;
    return bids_.rbegin()->first;   // std::map trié → O(1)
}

double OrderBookMap::getBestAsk() const {
    if (asks_.empty()) return 0.0;
    return asks_.begin()->first;    // O(1)
}

int OrderBookMap::getTotalBidsCount() const {
    int n = 0;
    for (const auto& [price, orders] : bids_)
        n += static_cast<int>(orders.size());
    return n;
}

int OrderBookMap::getTotalAsksCount() const {
    int n = 0;
    for (const auto& [price, orders] : asks_)
        n += static_cast<int>(orders.size());
    return n;
}
