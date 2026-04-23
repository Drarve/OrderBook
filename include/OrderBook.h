//
// Created by evrard.mathieu on 20/04/2026.
//

#ifndef ORDERBOOK_ORDERBOOK_H
#define ORDERBOOK_ORDERBOOK_H

#include <unordered_map>
#include <vector>

constexpr int MAX_PRICE = 200000; // ex: 2000.00
enum class Side { Buy, Sell };

struct Order {
    int id;
    Side side;
    double price;
    int quantity;
};

class OrderBook {
private:
    std::vector<Order> bids_[MAX_PRICE];
    std::vector<Order> asks_[MAX_PRICE];
    int best_bid_ = 0;
    int best_ask_ = MAX_PRICE;

public:
    void addOrder(Order& order);
    void addBid(Order& order);
    void addAsk(Order& order);
    [[nodiscard]] double getBestBidPrice() const;
    [[nodiscard]] double getBestAskPrice() const;

    void removeOrder(long long id);

    void match(Order& incomingOrder);

    inline int priceToIndex(double price) const {
        return static_cast<int>(price * 100); // précision centimes
    }
};

#endif //ORDERBOOK_ORDERBOOK_H
