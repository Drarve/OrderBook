//
// Created by evrard.mathieu on 20/04/2026.
//

#include "OrderBook.h"
#include <algorithm>

// ─── helpers privés ────────────────────────────────────────────────────────

void OrderBook::recalcBid(int from) {
    while (from > 0 && bids_[from].head == -1)
        --from;
    best_bid_ = from;
}

void OrderBook::recalcAsk(int from) {
    while (from < MAX_PRICE && asks_[from].head == -1)
        ++from;
    best_ask_ = from;
}

// ─── addOrder ──────────────────────────────────────────────────────────────

int OrderBook::addOrder(int price, int qty, bool is_buy) {
    if (price <= 0 || price >= MAX_PRICE || qty <= 0)
        return qty;   // ordre invalide, rien inséré

    // Essai de match immédiat
    if (is_buy)
        matchBuy(qty, price);
    else
        matchSell(qty, price);

    if (qty <= 0)
        return 0;   // fully matched

    // Insertion du reliquat dans le book
    int idx = pool_.allocate();
    Order& o = pool_.get(idx);
    o.price    = price;
    o.quantity = qty;
    o.next     = -1;

    auto& level = is_buy ? bids_[price] : asks_[price];
    if (level.tail == -1) {
        level.head = level.tail = idx;
    } else {
        pool_.get(level.tail).next = idx;
        level.tail = idx;
    }

    if (is_buy  && price > best_bid_) best_bid_ = price;
    if (!is_buy && price < best_ask_) best_ask_ = price;

    return 0;
}

// ─── matchBuy ──────────────────────────────────────────────────────────────

void OrderBook::matchBuy(int& qty, int price_limit) {
    while (qty > 0 && best_ask_ <= price_limit) {
        auto& level = asks_[best_ask_];

        while (level.head != -1 && qty > 0) {
            int    idx = level.head;
            Order& o   = pool_.get(idx);

            int traded = std::min(qty, o.quantity);
            qty        -= traded;
            o.quantity -= traded;

            if (o.quantity == 0) {
                level.head = o.next;
                if (level.head == -1) level.tail = -1;
                pool_.deallocate(idx);
            }
        }

        if (level.head == -1)
            recalcAsk(best_ask_);
    }
}

// ─── matchSell ─────────────────────────────────────────────────────────────

void OrderBook::matchSell(int& qty, int price_limit) {
    while (qty > 0 && best_bid_ >= price_limit && best_bid_ > 0) {
        auto& level = bids_[best_bid_];

        while (level.head != -1 && qty > 0) {
            int    idx = level.head;
            Order& o   = pool_.get(idx);

            int traded = std::min(qty, o.quantity);
            qty        -= traded;
            o.quantity -= traded;

            if (o.quantity == 0) {
                level.head = o.next;
                if (level.head == -1) level.tail = -1;
                pool_.deallocate(idx);
            }
        }

        if (level.head == -1)
            recalcBid(best_bid_);
    }
}
