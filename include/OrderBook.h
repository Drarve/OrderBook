//
// Created by evrard.mathieu on 20/04/2026.
//

#ifndef ORDERBOOK_ORDERBOOK_H
#define ORDERBOOK_ORDERBOOK_H

#include "OrderPool.h"
#include <cstdint>

static constexpr int MAX_PRICE = 20000;
static constexpr int N_WORDS   = (MAX_PRICE + 63) / 64;  // 313 mots de 64 bits

// Position du bit le plus haut (MSB) en O(1) — instruction BSR du CPU.
inline int highest_bit(uint64_t w) { return 63 - __builtin_clzll(w); }

// Position du bit le plus bas (LSB) en O(1) — instruction BSF du CPU.
inline int lowest_bit(uint64_t w)  { return __builtin_ctzll(w); }

struct PriceLevel {
    int head = -1;
    int tail = -1;
};

class OrderBook {
private:
    PriceLevel bids_[MAX_PRICE];
    PriceLevel asks_[MAX_PRICE];

    int best_bid_ = 0;          // 0         → aucun bid
    int best_ask_ = MAX_PRICE;  // MAX_PRICE  → aucun ask

    // Tableaux de mots 64 bits : bit i allumé ↔ niveau i a au moins un ordre.
    // Accès direct aux words permet d'utiliser BSR/BSF sans passer par std::bitset.
    uint64_t bid_words_[N_WORDS] = {};
    uint64_t ask_words_[N_WORDS] = {};

    OrderPool pool_;

    void recalcBid(int from);
    void recalcAsk(int from);

public:
    int  addOrder(int price, int qty, bool is_buy);
    void matchBuy (int& qty, int price_limit);
    void matchSell(int& qty, int price_limit);

    int  getBestBidPrice() const { return best_bid_ == 0         ? 0 : best_bid_; }
    int  getBestAskPrice() const { return best_ask_ == MAX_PRICE ? 0 : best_ask_; }
    bool hasBids() const { return best_bid_ > 0; }
    bool hasAsks() const { return best_ask_ < MAX_PRICE; }
};

#endif // ORDERBOOK_ORDERBOOK_H