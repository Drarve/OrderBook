//
// Created by evrard.mathieu on 22/04/2026.
//

#ifndef ORDERBOOK_ORDERBOOKMAP_H
#define ORDERBOOK_ORDERBOOKMAP_H

#include <map>
#include <vector>

// Struct indépendante de Order (version lisible, prix en double)
enum class Side { Buy, Sell };

struct OrderM {
    long long id       = 0;
    Side      side     = Side::Buy;
    double    price    = 0.0;
    int       quantity = 0;
};

class OrderBookMap {
private:
    // std::map trié → best bid = rbegin(), best ask = begin()
    std::map<double, std::vector<OrderM>> bids_;
    std::map<double, std::vector<OrderM>> asks_;

    bool matchOrder(OrderM& order);   // modifie order.quantity en place

public:
    OrderBookMap() = default;

    void addOrder(const OrderM& order);
    void removeOrder(long long id);

    [[nodiscard]] double getBestBid()        const;
    [[nodiscard]] double getBestAsk()        const;
    [[nodiscard]] int    getTotalBidsCount() const;
    [[nodiscard]] int    getTotalAsksCount() const;
};

#endif // ORDERBOOK_ORDERBOOKMAP_H
