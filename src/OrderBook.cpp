//
// Created by evrard.mathieu on 20/04/2026.
//

#include "../include/OrderBook.h"

#include <algorithm>
#include <iostream>

void OrderBook::addOrder(Order& order) {
    if (order.side == Side::Buy) {
        addBid(order);
    } else {
        addAsk(order);
    }
}

void OrderBook::addBid(Order& order) {
    match(order);
    const int idx = priceToIndex(order.price);
    bids_[idx].push_back(order);
    if (idx > best_bid_) best_bid_ = idx;
}

void OrderBook::addAsk(Order& order) {
    match(order);
    const int idx = priceToIndex(order.price);
    asks_[idx].push_back(order);
    if (idx < best_ask_) best_ask_ = idx;
}

double OrderBook::getBestBidPrice() const {
    return best_bid_ / 100.0;
}

double OrderBook::getBestAskPrice() const {
    return best_ask_ / 100.0;
}

void OrderBook::removeOrder(long long id) {
    // later
}

void OrderBook::match(Order& incoming) {
    int idx = priceToIndex(incoming.price);
    if (incoming.side == Side::Buy) {
        std::cout << "[match] BUY order matching - ID: " << incoming.id << ", Price: " << incoming.price
                  << ", Initial Quantity: " << incoming.quantity << std::endl;

        for (int price = best_ask_; price < idx && price < MAX_PRICE && incoming.quantity > 0; price++) {
            auto& level = asks_[price];
            for (auto& order : level) {
                if (incoming.quantity == 0)
                    break;
                int traded = std::min(order.quantity, incoming.quantity);
                incoming.quantity -= traded;
                order.quantity -= traded;
                std::cout << "  -> Matched " << traded << " units at price " << (price / 100.0)
                          << " with order ID: " << order.id << std::endl;
            }
            //delete les ordres traités
            level.erase(std::remove_if(level.begin(), level.end(), [](const Order& order) {return order.quantity == 0; }));
        }

        if (incoming.quantity > 0) {
            std::cout << "[match] Remaining quantity to place: " << incoming.quantity << std::endl;
        } else {
            std::cout << "[match] Order fully matched" << std::endl;
        }
    }
    else {
        std::cout << "[match] SELL order matching - ID: " << incoming.id << ", Price: " << incoming.price
                  << ", Initial Quantity: " << incoming.quantity << std::endl;

        for (int price = best_bid_; price > idx && price >= 0 && incoming.quantity > 0; price--) {
            auto& level = bids_[price];
            for (auto& order : level) {
                if (incoming.quantity == 0)
                    break;
                int traded = std::min(order.quantity, incoming.quantity);
                incoming.quantity -= traded;
                order.quantity -= traded;
                std::cout << "  -> Matched " << traded << " units at price " << (price / 100.0)
                          << " with order ID: " << order.id << std::endl;
            }
            // delete les ordres traités
            level.erase(std::remove_if(level.begin(), level.end(), [](const Order& order) {return order.quantity == 0; }));
        }

        if (incoming.quantity > 0) {
            std::cout << "[match] Remaining quantity to place: " << incoming.quantity << std::endl;
        } else {
            std::cout << "[match] Order fully matched" << std::endl;
        }
    }
}
