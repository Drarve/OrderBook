//
// Created by evrard.mathieu on 20/04/2026.
//

#include "OrderBook.h"

void OrderBook::addOrder(const Order& order) {
    if (order.side == Side::Buy) {
        addBid(order);
    } else {
        addAsk(order);
    }
}

void OrderBook::addBid(const Order& order) {
    Order& bestBid = bids_[bestBidId_];
    if (match(order)) {
        int newQty = order.quantity;
        if (order.side == Side::Buy) {
            if (order.quantity < bestBid.quantity) {
                bestBid.quantity -= order.quantity;
            }
            else {
                while (newQty > 0) {
                    newQty -= bestBid.quantity;
                    removeOrder(bestBid.id);
                    bestBid = bids_[bestBidId_];
                }
            }
        }
    }
    const int idx = priceToIndex(order.price);
    bids[idx].push_back(order);
    if (idx > best_bid) best_bid = idx;
}

void OrderBook::addAsk(const Order& order) {
    Order& bestAsk = asks_[bestAskId_];
    if (match(order)) {
        int newQty = order.quantity;
        if (order.side == Side::Sell) {
            if (order.quantity < bestAsk.quantity) {
                bestAsk.quantity -= order.quantity;
            }
            else {
                while (newQty > 0) {
                    newQty -= bestAsk.quantity;
                    removeOrder(bestAsk.id);
                    bestAsk = asks_[bestAskId_];
                }
            }
        }
    }
    const int idx = priceToIndex(order.price);
    asks[idx].push_back(order);
    if (idx < best_ask) best_ask = idx;
}

double OrderBook::getBestBidPrice() const {
    return best_bid / 100.0;
}

double OrderBook::getBestAskPrice() const {
    return best_ask / 100.0;
}

void OrderBook::refreshBestBidPrice() {
    for (const auto& order : bids_) {
        if (order.price > bestBid_.price || bestBid_.price == 0.0) {
            bestBid_ = order;
        }
    }
}

void OrderBook::refreshBestAskPrice() {
    for (const auto& order : asks_) {
        if (order.price < bestAsk_.price || bestAsk_.price == 0.0) {
            bestAsk_ = order;
        }
    }
}

void OrderBook::removeOrder(long long id) {
    // later
}

void OrderBook::match(const Order& incoming) const {
    int idx = priceToIndex(incoming.price);
    int quantity = incoming.quantity;
    if (incoming.side == Side::Buy) {
        for (int price = best_ask; price < idx &&  quantity > 0; price++) {
            auto& level = asks_[price];
            for (auto& order : level) {
                if (quantity == 0)
                    break;
                int traded = std::min(order.quantity, quantity);
                quantity -= traded;
                order.quantity -= traded;
            }
            //delete les ordres traités
            level.erase(std::remove_if(level.begin(), level.end(), [](const Order& order) {return order.quantity == 0; }));
        }
    }
    else {
        for (int price = best_bid; price > idx && quantity > 0; price--) {
            auto& level = bids_[price];
            for (auto& order : level) {
                if (quantity == 0)
                    break;
                int traded = std::min(order.quantity, quantity);
                quantity -= traded;
                order.quantity -= traded;
            }
            // delete les ordres traités
            level.erase(std::remove_if(level.begin(), level.end(), [](const Order& order) {return order.quantity == 0; }));
        }
    }
}
