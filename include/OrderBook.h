//
// Created by evrard.mathieu on 20/04/2026.
//

#ifndef ORDERBOOK_ORDERBOOK_H
#define ORDERBOOK_ORDERBOOK_H

#include "OrderPool.h"
#include <bitset>

struct PriceLevel {
    int head = -1;
    int tail = -1;
};

constexpr int MAX_PRICE = 20000;

class OrderBook {
private:
    PriceLevel bids_[MAX_PRICE];
    PriceLevel asks_[MAX_PRICE];

    int best_bid_ = 0;           // 0  = aucun bid
    int best_ask_ = MAX_PRICE;   // MAX_PRICE = aucun ask

    std::bitset<MAX_PRICE> active_bids_;  // bit i = 1 → niveau i a des ordres
    std::bitset<MAX_PRICE> active_asks_;

    OrderPool pool_;

    // Recalcule best_bid_ vers le bas depuis `from`
    void recalcBid(int from);
    // Recalcule best_ask_ vers le haut depuis `from`
    void recalcAsk(int from);

public:
    // Ajoute un ordre. Retourne la quantité restante non matchée (0 = fully matched).
    int addOrder(int price, int qty, bool is_buy);

    // Matche un ordre d'achat agressif contre les asks existants.
    // qty est modifié en place (quantité restante après match).
    void matchBuy(int& qty, int price_limit);

    // Matche un ordre de vente agressif contre les bids existants.
    void matchSell(int& qty, int price_limit);

    // Accesseurs
    int getBestBidPrice() const { return (best_bid_ == 0)         ? 0         : best_bid_; }
    int getBestAskPrice() const { return (best_ask_ == MAX_PRICE) ? 0         : best_ask_; }

    bool hasBids() const { return best_bid_ > 0; }
    bool hasAsks() const { return best_ask_ < MAX_PRICE; }
};

#endif // ORDERBOOK_ORDERBOOK_H
