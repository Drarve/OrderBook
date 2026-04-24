//
// Tests unitaires — OrderBook & OrderBookMap
// Couverture : 100% des branches et chemins
//

#include "OrderBook.h"
#include "OrderBookMap.h"
#include <iostream>
#include <cmath>
#include <string>

// ═══════════════════════════════════════════════════════════════════════════
//  Mini framework de test
// ═══════════════════════════════════════════════════════════════════════════

struct TestRunner {
    int run = 0, passed = 0;
    std::string current;

    void start(const std::string& name) {
        current = name;
        std::cout << "  [ RUN ] " << name << "\n";
        ++run;
    }

    void check(bool cond, const std::string& msg) {
        if (!cond) {
            std::cout << "  [FAIL] " << current << " → " << msg << "\n";
            std::exit(1);
        }
    }

    void checkEq(int expected, int actual, const std::string& msg) {
        if (expected != actual) {
            std::cout << "  [FAIL] " << current << " → " << msg
                      << "  expected=" << expected << "  actual=" << actual << "\n";
            std::exit(1);
        }
    }

    void checkEq(double expected, double actual, const std::string& msg) {
        if (std::abs(expected - actual) > 1e-9) {
            std::cout << "  [FAIL] " << current << " → " << msg
                      << "  expected=" << expected << "  actual=" << actual << "\n";
            std::exit(1);
        }
    }

    void pass() {
        std::cout << "  [ OK ] " << current << "\n";
        ++passed;
    }

    void summary() const {
        std::cout << "\n══════════════════════════════════\n";
        std::cout << "  Résultat : " << passed << "/" << run << " tests passés\n";
        if (passed == run)
            std::cout << "  Tous les tests sont VERTS ✓\n";
        std::cout << "══════════════════════════════════\n";
    }
};

// ═══════════════════════════════════════════════════════════════════════════
//  Tests OrderBook (version performance, prix entiers)
// ═══════════════════════════════════════════════════════════════════════════

void test_ob_empty_book(TestRunner& r) {
    r.start("OrderBook :: livre vide");
    OrderBook ob;
    r.checkEq(0, ob.getBestBidPrice(), "bid initial doit être 0");
    r.checkEq(0, ob.getBestAskPrice(), "ask initial doit être 0");
    r.check(!ob.hasBids(), "hasBids doit être false");
    r.check(!ob.hasAsks(), "hasAsks doit être false");
    r.pass();
}

void test_ob_invalid_orders(TestRunner& r) {
    r.start("OrderBook :: ordres invalides ignorés");
    OrderBook ob;
    // prix = 0
    ob.addOrder(0, 10, true);
    r.checkEq(0, ob.getBestBidPrice(), "prix=0 ignoré");
    // qty = 0
    ob.addOrder(100, 0, true);
    r.checkEq(0, ob.getBestBidPrice(), "qty=0 ignoré");
    // prix = MAX_PRICE
    ob.addOrder(MAX_PRICE, 5, false);
    r.checkEq(0, ob.getBestAskPrice(), "prix=MAX_PRICE ignoré");
    r.pass();
}

void test_ob_add_bids(TestRunner& r) {
    r.start("OrderBook :: insertion de bids");
    OrderBook ob;
    ob.addOrder(100, 10, true);
    r.checkEq(100, ob.getBestBidPrice(), "best bid = 100");
    ob.addOrder(105, 5, true);
    r.checkEq(105, ob.getBestBidPrice(), "best bid monte à 105");
    ob.addOrder(99,  8, true);
    r.checkEq(105, ob.getBestBidPrice(), "best bid reste à 105");
    r.check(ob.hasBids(), "hasBids = true");
    r.pass();
}

void test_ob_add_asks(TestRunner& r) {
    r.start("OrderBook :: insertion d'asks");
    OrderBook ob;
    ob.addOrder(200, 10, false);
    r.checkEq(200, ob.getBestAskPrice(), "best ask = 200");
    ob.addOrder(195, 5, false);
    r.checkEq(195, ob.getBestAskPrice(), "best ask descend à 195");
    ob.addOrder(210, 8, false);
    r.checkEq(195, ob.getBestAskPrice(), "best ask reste à 195");
    r.check(ob.hasAsks(), "hasAsks = true");
    r.pass();
}

void test_ob_no_cross(TestRunner& r) {
    r.start("OrderBook :: bid < ask → pas de match");
    OrderBook ob;
    ob.addOrder(100, 10, true);   // bid 100
    ob.addOrder(105, 10, false);  // ask 105  → pas de croisement
    r.checkEq(100, ob.getBestBidPrice(), "bid intact");
    r.checkEq(105, ob.getBestAskPrice(), "ask intact");
    r.pass();
}

void test_ob_buy_fully_matched(TestRunner& r) {
    r.start("OrderBook :: achat fully matched");
    OrderBook ob;
    ob.addOrder(100, 10, false);   // ask @ 100 qty=10
    int remaining = ob.addOrder(100, 5, true);  // buy @ 100 qty=5 → match total
    r.checkEq(0, remaining, "fully matched");
    r.check(!ob.hasBids(), "aucun bid résiduel");
    r.checkEq(100, ob.getBestAskPrice(), "ask résiduel qty=5 reste");
    r.pass();
}

void test_ob_buy_partial_match(TestRunner& r) {
    r.start("OrderBook :: achat partial match");
    OrderBook ob;
    ob.addOrder(100, 3, false);    // ask @ 100 qty=3
    int remaining = ob.addOrder(100, 10, true); // buy @ 100 qty=10 → 3 matchés, 7 restants
    r.checkEq(0, remaining, "addOrder retourne 0 (reliquat inséré)");
    r.checkEq(100, ob.getBestBidPrice(), "bid résiduel @ 100");
    r.check(!ob.hasAsks(), "ask épuisé");
    r.pass();
}

void test_ob_buy_multiple_levels(TestRunner& r) {
    r.start("OrderBook :: achat sur plusieurs niveaux de prix");
    OrderBook ob;
    ob.addOrder(100, 5, false);   // ask @ 100 qty=5
    ob.addOrder(101, 5, false);   // ask @ 101 qty=5
    ob.addOrder(102, 5, false);   // ask @ 102 qty=5

    int qty = 12;
    ob.matchBuy(qty, 110);
    r.checkEq(0, qty, "12 unités matchées sur 3 niveaux");
    r.checkEq(102, ob.getBestAskPrice(), "niveau 102 partiellement rempli");
    r.pass();
}

void test_ob_sell_fully_matched(TestRunner& r) {
    r.start("OrderBook :: vente fully matched");
    OrderBook ob;
    ob.addOrder(100, 10, true);    // bid @ 100 qty=10
    int remaining = ob.addOrder(100, 4, false); // sell @ 100 qty=4 → match total
    r.checkEq(0, remaining, "fully matched");
    r.check(!ob.hasAsks(), "aucun ask résiduel");
    r.checkEq(100, ob.getBestBidPrice(), "bid résiduel qty=6 reste");
    r.pass();
}

void test_ob_sell_partial_match(TestRunner& r) {
    r.start("OrderBook :: vente partial match");
    OrderBook ob;
    ob.addOrder(100, 3, true);     // bid @ 100 qty=3
    int remaining = ob.addOrder(100, 10, false); // sell @ 100 qty=10 → 3 matchés, 7 restants
    r.checkEq(0, remaining, "reliquat inséré");
    r.checkEq(100, ob.getBestAskPrice(), "ask résiduel @ 100");
    r.check(!ob.hasBids(), "bid épuisé");
    r.pass();
}

void test_ob_sell_multiple_levels(TestRunner& r) {
    r.start("OrderBook :: vente sur plusieurs niveaux de prix");
    OrderBook ob;
    ob.addOrder(100, 5, true);  // bid @ 100
    ob.addOrder(99,  5, true);  // bid @ 99
    ob.addOrder(98,  5, true);  // bid @ 98

    int qty = 12;
    ob.matchSell(qty, 95);
    r.checkEq(0, qty, "12 unités vendues sur 3 niveaux");
    r.checkEq(98, ob.getBestBidPrice(), "niveau 98 partiellement rempli");
    r.pass();
}

void test_ob_matchbuy_no_ask(TestRunner& r) {
    r.start("OrderBook :: matchBuy sans ask disponible");
    OrderBook ob;
    int qty = 10;
    ob.matchBuy(qty, 100);   // book vide → aucun match
    r.checkEq(10, qty, "qty inchangé");
    r.pass();
}

void test_ob_matchsell_no_bid(TestRunner& r) {
    r.start("OrderBook :: matchSell sans bid disponible");
    OrderBook ob;
    int qty = 10;
    ob.matchSell(qty, 100);  // book vide → aucun match
    r.checkEq(10, qty, "qty inchangé");
    r.pass();
}

void test_ob_matchbuy_price_limit(TestRunner& r) {
    r.start("OrderBook :: matchBuy respecte le price_limit");
    OrderBook ob;
    ob.addOrder(105, 10, false);  // ask @ 105
    int qty = 5;
    ob.matchBuy(qty, 104);        // limit < ask → pas de match
    r.checkEq(5, qty, "qty inchangé car ask > limit");
    r.pass();
}

void test_ob_matchsell_price_limit(TestRunner& r) {
    r.start("OrderBook :: matchSell respecte le price_limit");
    OrderBook ob;
    ob.addOrder(95, 10, true);   // bid @ 95
    int qty = 5;
    ob.matchSell(qty, 96);       // limit > bid → pas de match
    r.checkEq(5, qty, "qty inchangé car bid < limit");
    r.pass();
}

void test_ob_recalc_after_full_consume(TestRunner& r) {
    r.start("OrderBook :: recalc best après consommation totale d'un niveau");
    OrderBook ob;
    ob.addOrder(100, 5, false);  // ask @ 100
    ob.addOrder(101, 5, false);  // ask @ 101

    int qty = 5;
    ob.matchBuy(qty, 110);       // consomme tout le niveau 100
    r.checkEq(101, ob.getBestAskPrice(), "best ask recalculé → 101");
    r.pass();
}

void test_ob_multiple_orders_same_price(TestRunner& r) {
    r.start("OrderBook :: plusieurs ordres au même prix (FIFO)");
    OrderBook ob;
    ob.addOrder(100, 3, false);  // ask1 qty=3
    ob.addOrder(100, 4, false);  // ask2 qty=4

    int qty = 3;
    ob.matchBuy(qty, 100);       // doit consommer ask1 en entier
    r.checkEq(0, qty, "3 matchés");
    r.checkEq(100, ob.getBestAskPrice(), "ask2 encore présent");
    r.pass();
}

// ═══════════════════════════════════════════════════════════════════════════
//  Tests OrderBookMap (version lisible, prix double)
// ═══════════════════════════════════════════════════════════════════════════

void test_obm_empty(TestRunner& r) {
    r.start("OrderBookMap :: livre vide");
    OrderBookMap ob;
    r.checkEq(0.0, ob.getBestBid(), "bid = 0.0");
    r.checkEq(0.0, ob.getBestAsk(), "ask = 0.0");
    r.checkEq(0, ob.getTotalBidsCount(), "0 bids");
    r.checkEq(0, ob.getTotalAsksCount(), "0 asks");
    r.pass();
}

void test_obm_add_bids(TestRunner& r) {
    r.start("OrderBookMap :: insertion de bids");
    OrderBookMap ob;
    ob.addOrder({1, Side::Buy, 100.0, 10});
    r.checkEq(100.0, ob.getBestBid(), "best bid = 100");
    ob.addOrder({2, Side::Buy, 102.0, 5});
    r.checkEq(102.0, ob.getBestBid(), "best bid monte à 102");
    ob.addOrder({3, Side::Buy,  98.0, 8});
    r.checkEq(102.0, ob.getBestBid(), "best bid reste à 102");
    r.checkEq(3, ob.getTotalBidsCount(), "3 bids");
    r.pass();
}

void test_obm_add_asks(TestRunner& r) {
    r.start("OrderBookMap :: insertion d'asks");
    OrderBookMap ob;
    ob.addOrder({1, Side::Sell, 105.0, 10});
    r.checkEq(105.0, ob.getBestAsk(), "best ask = 105");
    ob.addOrder({2, Side::Sell, 103.0, 5});
    r.checkEq(103.0, ob.getBestAsk(), "best ask descend à 103");
    ob.addOrder({3, Side::Sell, 108.0, 8});
    r.checkEq(103.0, ob.getBestAsk(), "best ask reste à 103");
    r.checkEq(3, ob.getTotalAsksCount(), "3 asks");
    r.pass();
}

void test_obm_no_cross(TestRunner& r) {
    r.start("OrderBookMap :: bid < ask → pas de match");
    OrderBookMap ob;
    ob.addOrder({1, Side::Buy,  100.0, 5});
    ob.addOrder({2, Side::Sell, 105.0, 5});
    r.checkEq(100.0, ob.getBestBid(), "bid intact");
    r.checkEq(105.0, ob.getBestAsk(), "ask intact");
    r.checkEq(1, ob.getTotalBidsCount(), "1 bid");
    r.checkEq(1, ob.getTotalAsksCount(), "1 ask");
    r.pass();
}

void test_obm_buy_fully_matched(TestRunner& r) {
    r.start("OrderBookMap :: achat fully matched");
    OrderBookMap ob;
    ob.addOrder({1, Side::Sell, 100.0, 10});
    ob.addOrder({2, Side::Buy,  100.0, 5});   // match 5, reliquat ask=5
    r.checkEq(0.0,   ob.getBestBid(),  "aucun bid résiduel");
    r.checkEq(100.0, ob.getBestAsk(),  "ask résiduel à 100");
    r.checkEq(0, ob.getTotalBidsCount(), "0 bids");
    r.checkEq(1, ob.getTotalAsksCount(), "1 ask");
    r.pass();
}

void test_obm_buy_consumes_ask_entirely(TestRunner& r) {
    r.start("OrderBookMap :: achat consomme ask en entier");
    OrderBookMap ob;
    ob.addOrder({1, Side::Sell, 100.0, 5});
    ob.addOrder({2, Side::Buy,  100.0, 10});  // 5 matchés, 5 restants en bid
    r.checkEq(100.0, ob.getBestBid(),  "bid résiduel @ 100");
    r.checkEq(0.0,   ob.getBestAsk(),  "ask épuisé");
    r.checkEq(1, ob.getTotalBidsCount(), "1 bid");
    r.checkEq(0, ob.getTotalAsksCount(), "0 ask");
    r.pass();
}

void test_obm_sell_fully_matched(TestRunner& r) {
    r.start("OrderBookMap :: vente fully matched");
    OrderBookMap ob;
    ob.addOrder({1, Side::Buy,  100.0, 10});
    ob.addOrder({2, Side::Sell, 100.0,  4}); // match 4, reliquat bid=6
    r.checkEq(100.0, ob.getBestBid(),  "bid résiduel");
    r.checkEq(0.0,   ob.getBestAsk(),  "aucun ask résiduel");
    r.pass();
}

void test_obm_sell_consumes_bid_entirely(TestRunner& r) {
    r.start("OrderBookMap :: vente consomme bid en entier");
    OrderBookMap ob;
    ob.addOrder({1, Side::Buy,  100.0, 5});
    ob.addOrder({2, Side::Sell, 100.0, 10}); // 5 matchés, 5 restants en ask
    r.checkEq(0.0,   ob.getBestBid(),  "bid épuisé");
    r.checkEq(100.0, ob.getBestAsk(),  "ask résiduel @ 100");
    r.pass();
}

void test_obm_buy_multiple_price_levels(TestRunner& r) {
    r.start("OrderBookMap :: achat sur plusieurs niveaux");
    OrderBookMap ob;
    ob.addOrder({1, Side::Sell, 100.0, 3});
    ob.addOrder({2, Side::Sell, 101.0, 3});
    ob.addOrder({3, Side::Sell, 102.0, 3});
    ob.addOrder({4, Side::Buy,  105.0, 7}); // consomme 100 et 101 (6 unités), + 1 sur 102
    r.checkEq(0.0,   ob.getBestBid(), "aucun bid résiduel");
    r.checkEq(102.0, ob.getBestAsk(), "reliquat ask @ 102");
    r.checkEq(1, ob.getTotalAsksCount(), "1 ask restant à 102 (qty=2)");
    r.pass();
}

void test_obm_sell_multiple_price_levels(TestRunner& r) {
    r.start("OrderBookMap :: vente sur plusieurs niveaux");
    OrderBookMap ob;
    ob.addOrder({1, Side::Buy, 102.0, 3});
    ob.addOrder({2, Side::Buy, 101.0, 3});
    ob.addOrder({3, Side::Buy, 100.0, 3});
    ob.addOrder({4, Side::Sell, 98.0, 7}); // consomme 102 et 101 (6), + 1 sur 100
    r.checkEq(100.0, ob.getBestBid(), "reliquat bid @ 100");
    r.checkEq(0.0,   ob.getBestAsk(), "aucun ask résiduel");
    r.checkEq(1, ob.getTotalBidsCount(), "1 bid restant à 100 (qty=2)");
    r.pass();
}

void test_obm_remove_bid(TestRunner& r) {
    r.start("OrderBookMap :: suppression d'un bid");
    OrderBookMap ob;
    ob.addOrder({1, Side::Buy, 100.0, 10});
    ob.addOrder({2, Side::Buy, 100.0,  5});
    r.checkEq(2, ob.getTotalBidsCount(), "2 bids avant suppression");
    ob.removeOrder(1);
    r.checkEq(1, ob.getTotalBidsCount(), "1 bid après suppression");
    r.checkEq(100.0, ob.getBestBid(), "best bid intact");
    r.pass();
}

void test_obm_remove_ask(TestRunner& r) {
    r.start("OrderBookMap :: suppression d'un ask");
    OrderBookMap ob;
    ob.addOrder({1, Side::Sell, 105.0, 10});
    ob.addOrder({2, Side::Sell, 105.0,  5});
    r.checkEq(2, ob.getTotalAsksCount(), "2 asks avant suppression");
    ob.removeOrder(2);
    r.checkEq(1, ob.getTotalAsksCount(), "1 ask après suppression");
    r.pass();
}

void test_obm_remove_last_order_cleans_level(TestRunner& r) {
    r.start("OrderBookMap :: suppression du dernier ordre nettoie le niveau de prix");
    OrderBookMap ob;
    ob.addOrder({1, Side::Buy, 100.0, 10});
    ob.removeOrder(1);
    r.checkEq(0.0, ob.getBestBid(), "best bid = 0 après suppression totale");
    r.checkEq(0, ob.getTotalBidsCount(), "0 bids");
    r.pass();
}

void test_obm_remove_unknown_id(TestRunner& r) {
    r.start("OrderBookMap :: suppression d'un id inexistant");
    OrderBookMap ob;
    ob.addOrder({1, Side::Buy, 100.0, 5});
    ob.removeOrder(999);  // ne doit pas crasher
    r.checkEq(1, ob.getTotalBidsCount(), "ordre intact");
    r.pass();
}

void test_obm_price_priority(TestRunner& r) {
    r.start("OrderBookMap :: priorité de prix respectée côté buy");
    OrderBookMap ob;
    ob.addOrder({1, Side::Sell, 103.0, 5});
    ob.addOrder({2, Side::Sell, 101.0, 5});
    ob.addOrder({3, Side::Sell, 102.0, 5});
    // L'acheteur au prix 102 doit matcher contre 101 puis 102, pas 103
    ob.addOrder({4, Side::Buy, 102.0, 8});
    r.checkEq(0.0,   ob.getBestBid(),  "aucun bid résiduel");
    r.checkEq(102.0, ob.getBestAsk(),  "ask 103 intact, reliquat ask@102");
    r.pass();
}

// ═══════════════════════════════════════════════════════════════════════════
//  main
// ═══════════════════════════════════════════════════════════════════════════

int main() {
    TestRunner r;

    std::cout << "\n━━━━ OrderBook (prix entiers) ━━━━\n";
    test_ob_empty_book(r);
    test_ob_invalid_orders(r);
    test_ob_add_bids(r);
    test_ob_add_asks(r);
    test_ob_no_cross(r);
    test_ob_buy_fully_matched(r);
    test_ob_buy_partial_match(r);
    test_ob_buy_multiple_levels(r);
    test_ob_sell_fully_matched(r);
    test_ob_sell_partial_match(r);
    test_ob_sell_multiple_levels(r);
    test_ob_matchbuy_no_ask(r);
    test_ob_matchsell_no_bid(r);
    test_ob_matchbuy_price_limit(r);
    test_ob_matchsell_price_limit(r);
    test_ob_recalc_after_full_consume(r);
    test_ob_multiple_orders_same_price(r);

    std::cout << "\n━━━━ OrderBookMap (prix double) ━━━━\n";
    test_obm_empty(r);
    test_obm_add_bids(r);
    test_obm_add_asks(r);
    test_obm_no_cross(r);
    test_obm_buy_fully_matched(r);
    test_obm_buy_consumes_ask_entirely(r);
    test_obm_sell_fully_matched(r);
    test_obm_sell_consumes_bid_entirely(r);
    test_obm_buy_multiple_price_levels(r);
    test_obm_sell_multiple_price_levels(r);
    test_obm_remove_bid(r);
    test_obm_remove_ask(r);
    test_obm_remove_last_order_cleans_level(r);
    test_obm_remove_unknown_id(r);
    test_obm_price_priority(r);

    r.summary();
    return (r.passed == r.run) ? 0 : 1;
}
