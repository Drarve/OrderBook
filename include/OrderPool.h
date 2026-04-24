//
// Created by evrard.mathieu on 24/04/2026.
//

#ifndef ORDERBOOK_ORDERPOOL_H
#define ORDERBOOK_ORDERPOOL_H

constexpr int MAX_ORDERS = 1'000'000;

struct Order {
    int id       = 0;
    int price    = 0;   // prix en ticks (entier)
    int quantity = 0;
    int next     = -1;  // index du prochain ordre dans le pool
};

class OrderPool {
private:
    Order* pool_;
    int    free_head_ = 0;

public:
    OrderPool() : pool_(new Order[MAX_ORDERS]) {
        for (int i = 0; i < MAX_ORDERS - 1; ++i)
            pool_[i].next = i + 1;
        pool_[MAX_ORDERS - 1].next = -1;
    }
    ~OrderPool() { delete[] pool_; }
    OrderPool(const OrderPool&)            = delete;
    OrderPool& operator=(const OrderPool&) = delete;

    int allocate() {
        int idx = free_head_;
        free_head_ = pool_[idx].next;
        return idx;
    }

    void deallocate(int idx) {
        pool_[idx].next = free_head_;
        free_head_ = idx;
    }

    Order& get(int idx) { return pool_[idx]; }
    const Order& get(int idx) const { return pool_[idx]; }
};

#endif // ORDERBOOK_ORDERPOOL_H
