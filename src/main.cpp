#include <iostream>
#include <random>
#include "../include/OrderBook.h"

// TIP To <b>Run</b> code, press <shortcut actionId="Run"/> or click the <icon src="AllIcons.Actions.Execute"/> icon in the gutter.

int main() {
    OrderBook ob;

    // Générateur de nombres aléatoires
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> idDist(1, 10000);  // IDs aléatoires entre 1 et 10000
    std::uniform_int_distribution<> sideDist(0, 1);    // 0 pour Buy, 1 pour Sell
    std::uniform_real_distribution<> priceDist(10.0, 200.0);  // Prix entre 10.0 et 200.0
    std::uniform_int_distribution<> qtyDist(1, 100);   // Quantité entre 1 et 100

    for (int i = 0; i < 100; ++i) {
        int id = idDist(gen);
        Side side = (sideDist(gen) == 0) ? Side::Buy : Side::Sell;
        double price = priceDist(gen);
        int quantity = qtyDist(gen);

        Order order{id, side, price, quantity};

        if (side == Side::Buy) {
            ob.addOrder(order);
        } else {
            ob.addAsk(order);
        }
    }

    // Test rapide : afficher les meilleurs prix
    std::cout << "Meilleur prix d'achat : " << ob.getBestBidPrice() << std::endl;
    std::cout << "Meilleur prix de vente : " << ob.getBestAskPrice() << std::endl;

    return 0;
}