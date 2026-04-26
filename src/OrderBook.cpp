//
// Created by evrard.mathieu on 20/04/2026.
//

#include "OrderBook.h"
#include <algorithm>

// ─── recalcBid ─────────────────────────────────────────────────────────────
// Éteint le bit `from` et cherche le MSB vers le bas (prix décroissants).
// Complexité : O(N_WORDS) dans le pire cas absolu = 313 itérations.
// En pratique : 1 itération car le bid précédent est dans le même mot.

void OrderBook::recalcBid(int from) {
    // Éteint le bit du niveau épuisé
    bid_words_[from / 64] &= ~(1ULL << (from % 64));

    // Descend mot par mot depuis `from` jusqu'à 0
    int word = from / 64;

    // Premier mot : ignore les bits > from
    uint64_t w = bid_words_[word] & ((from % 64 == 63)
        ? ~0ULL
        : (1ULL << ((from % 64) + 1)) - 1ULL);

    while (true) {
        if (w) {
            best_bid_ = word * 64 + highest_bit(w);
            return;
        }
        if (word == 0) break;
        w = bid_words_[--word];
    }
    best_bid_ = 0;  // aucun bid restant
}

// ─── recalcAsk ─────────────────────────────────────────────────────────────
// Éteint le bit `from` et cherche le LSB vers le haut (prix croissants).

void OrderBook::recalcAsk(int from) {
    // Éteint le bit du niveau épuisé
    ask_words_[from / 64] &= ~(1ULL << (from % 64));

    // Monte mot par mot depuis `from` jusqu'à N_WORDS
    int word = from / 64;

    // Premier mot : ignore les bits < from
    uint64_t w = ask_words_[word] & ~((1ULL << (from % 64)) - 1ULL);
    // Note : si from%64 == 0, le masque est ~0ULL & ask_words_[word] = ask_words_[word] ✓

    while (word < N_WORDS) {
        if (w) {
            best_ask_ = word * 64 + lowest_bit(w);
            return;
        }
        if (++word >= N_WORDS) break;
        w = ask_words_[word];
    }
    best_ask_ = MAX_PRICE;  // aucun ask restant
}

// ─── addOrder ──────────────────────────────────────────────────────────────

int OrderBook::addOrder(int price, int qty, bool is_buy) {
    if (price <= 0 || price >= MAX_PRICE || qty <= 0)
        return qty;

    // Match immédiat
    if (is_buy)  matchBuy (qty, price);
    else         matchSell(qty, price);

    if (qty <= 0) return 0;

    // Insertion du reliquat
    int idx = pool_.allocate();
    Order& o = pool_.get(idx);
    o.price    = price;
    o.quantity = qty;
    o.next     = -1;

    auto& level = is_buy ? bids_[price] : asks_[price];
    if (level.tail == -1) {
        level.head = level.tail = idx;
        // Allume le bit — premier ordre sur ce niveau
        if (is_buy) bid_words_[price / 64] |= (1ULL << (price % 64));
        else        ask_words_[price / 64] |= (1ULL << (price % 64));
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