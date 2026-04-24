//
// Created by evrard.mathieu on 20/04/2026.
//

#include "OrderBook.h"
#include <algorithm>

// ─── helpers privés ────────────────────────────────────────────────────────

void OrderBook::recalcBid(int from) {
    active_bids_.reset(from);
    // std::bitset ne fournit pas _Find_prev, mais on peut simuler une recherche
    // vers le bas en masquant les bits > from puis en cherchant le dernier bit.
    // Astuce : on crée un masque des bits [0..from-1] grâce au shift et on
    // appelle _Find_next(0) pour obtenir le premier bit dans ce sous-ensemble.
    // Plutôt qu'un masque (coûteux sur 20 000 bits), on scanne par mots de 64 :
    // c'est au plus 313 itérations (20 000 / 64) dans le pire cas absolu,
    // et 1 itération dans le cas typique où le bid précédent est tout proche.
    int word = (from - 1) / 64;        // index du mot 64 bits contenant `from-1`
    int bit  = (from - 1) % 64;

    // Cherche dans le mot courant (bits 0..bit)
    while (word >= 0) {
        // Extrait les 64 bits du mot `word` via _Find_next sur une plage connue
        int base = word * 64;
        // Cherche le bit le plus haut dans [base .. base+bit]
        for (int b = (word == (from - 1) / 64 ? bit : 63); b >= 0; --b) {
            if (active_bids_.test(base + b)) {
                best_bid_ = base + b;
                return;
            }
        }
        --word;
        bit = 63;
    }
    best_bid_ = 0;   // aucun bid restant
}

void OrderBook::recalcAsk(int from) {
    active_asks_.reset(from);
    // _Find_next(from-1) cherche le prochain bit à 1 à partir de l'indice `from`.
    // Retourne MAX_PRICE (== bitset::size()) si aucun bit n'est allumé au-delà.
    int next = static_cast<int>(active_asks_._Find_next(from - 1));
    best_ask_ = next;   // vaut MAX_PRICE si aucun ask restant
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
        if (is_buy) active_bids_.set(price);
        else        active_asks_.set(price);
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
