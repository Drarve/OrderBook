#include <iostream>
#include <random>
#include "../include/OrderBook.h"

// TIP To <b>Run</b> code, press <shortcut actionId="Run"/> or click the <icon src="AllIcons.Actions.Execute"/> icon in the gutter.

int main() {
    OrderBook ob;



    // Test rapide : afficher les meilleurs prix
    std::cout << "Meilleur prix d'achat : " << ob.getBestBidPrice() << std::endl;
    std::cout << "Meilleur prix de vente : " << ob.getBestAskPrice() << std::endl;

    return 0;
}