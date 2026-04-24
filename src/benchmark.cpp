//
// Benchmark - OrderBook (array+pool) vs OrderBookMap (std::map)
//
// Four scenarios of increasing complexity:
//   1. Passive inserts (no matching)
//   2. Immediate full match (1 ask + 1 buy, same price)
//   3. Multi-level sweep (sweep N price levels, then refill)
//   4. Cancel by ID (OrderBookMap only - OrderBook has no ID tracking)
//
// OrderBook's pool allocates 1 M Order slots at construction: never
// recreate it inside a timed loop or construction cost dominates.
// Compile with -O2 for representative numbers.
//

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>

#include "OrderBook.h"
#include "OrderBookMap.h"

using Clock = std::chrono::high_resolution_clock;

static double ns_since(Clock::time_point t0) {
    return (double)std::chrono::duration_cast<std::chrono::nanoseconds>(
               Clock::now() - t0).count();
}

// ── Output ────────────────────────────────────────────────────────────────────

static constexpr int W_LABEL = 55;
static constexpr int W_OPS   =  9;
static constexpr int W_NS    =  9;
static constexpr int W_MOPS  =  8;

static void print_header() {
    std::cout
        << "  " << std::left  << std::setw(W_LABEL) << ""
        << std::right
        << std::setw(W_OPS)  << "ops"    << "  "
        << std::setw(W_NS)   << "ns/op"  << "     "
        << std::setw(W_MOPS) << "Mops/s" << "\n"
        << "  " << std::string(W_LABEL + W_OPS + W_NS + W_MOPS + 9, '-') << "\n";
}

static void print_row(const std::string& label, long long ops, double ns) {
    std::cout
        << "  " << std::left  << std::setw(W_LABEL) << label
        << std::right
        << std::setw(W_OPS)  << ops
        << "  " << std::setw(W_NS) << std::fixed << std::setprecision(1) << ns / ops
        << "     " << std::setw(W_MOPS) << std::setprecision(2) << ops / ns * 1e3 << "\n";
}

static void section(const std::string& title) {
    std::cout << "\n  -- " << title << "\n";
    print_header();
}

// ── Scenario parameters ───────────────────────────────────────────────────────

static constexpr int N_PASSIVE = 300'000;   // passive inserts
static constexpr int N_MATCH   = 500'000;   // 1:1 match pairs
static constexpr int LEVELS    =     500;   // price levels in sweep
static constexpr int REPS      =   2'000;   // sweep repetitions
static constexpr int N_REMOVE  =  10'000;   // cancel-by-ID entries

// ── Scenario 1: Passive inserts ───────────────────────────────────────────────
// Bids at prices [100..499], asks at [600..999]: spread never crossed.

static void bench_passive() {
    section("Scenario 1 - Passive inserts  (N=" + std::to_string(N_PASSIVE)
            + ", no matching, 400 distinct prices)");
    {
        OrderBook ob;
        auto t0 = Clock::now();
        for (int i = 0; i < N_PASSIVE; ++i)
            ob.addOrder(100 + (i % 400), 10, true);
        print_row("OrderBook    - addOrder bid", N_PASSIVE, ns_since(t0));
    }
    {
        OrderBook ob;
        auto t0 = Clock::now();
        for (int i = 0; i < N_PASSIVE; ++i)
            ob.addOrder(600 + (i % 400), 10, false);
        print_row("OrderBook    - addOrder ask", N_PASSIVE, ns_since(t0));
    }
    {
        OrderBookMap ob;
        auto t0 = Clock::now();
        for (int i = 0; i < N_PASSIVE; ++i)
            ob.addOrder({(long long)i, Side::Buy, 100.0 + (i % 400), 10});
        print_row("OrderBookMap - addOrder bid", N_PASSIVE, ns_since(t0));
    }
    {
        OrderBookMap ob;
        auto t0 = Clock::now();
        for (int i = 0; i < N_PASSIVE; ++i)
            ob.addOrder({(long long)i, Side::Sell, 600.0 + (i % 400), 10});
        print_row("OrderBookMap - addOrder ask", N_PASSIVE, ns_since(t0));
    }
}

// ── Scenario 2: Immediate full match ─────────────────────────────────────────
// Per iteration: add ask @ 1000 then buy @ 1000 - fully matched.
// Pool stays empty after each pair; book never accumulates state.

static void bench_immediate_match() {
    section("Scenario 2 - Immediate full match  (N=" + std::to_string(N_MATCH)
            + " ask+buy pairs)");
    {
        OrderBook ob;
        auto t0 = Clock::now();
        for (int i = 0; i < N_MATCH; ++i) {
            ob.addOrder(1000, 10, false);
            ob.addOrder(1000, 10, true);
        }
        print_row("OrderBook    - ask+buy pair @ 1000", N_MATCH, ns_since(t0));
    }
    {
        OrderBookMap ob;
        long long id = 0;
        auto t0 = Clock::now();
        for (int i = 0; i < N_MATCH; ++i) {
            ob.addOrder({id++, Side::Sell, 1000.0, 10});
            ob.addOrder({id++, Side::Buy,  1000.0, 10});
        }
        print_row("OrderBookMap - ask+buy pair @ 1000.0", N_MATCH, ns_since(t0));
    }
}

// ── Scenario 3: Multi-level sweep ────────────────────────────────────────────
// Pre-fill LEVELS asks at prices 1000..1000+LEVELS-1, plus a sentinel ask at
// price 1999 that is never swept (caps the recalcAsk linear scan in OrderBook).
// Each rep: sweep all LEVELS levels, then refill them.
// Reported ops = REPS (one "op" = one full sweep of LEVELS price levels).

static void bench_sweep() {
    section("Scenario 3 - Multi-level sweep  ("
            + std::to_string(LEVELS) + " levels/sweep x "
            + std::to_string(REPS) + " reps)");
    {
        OrderBook ob;
        for (int i = 0; i < LEVELS; ++i)
            ob.addOrder(1000 + i, 1, false);
        ob.addOrder(1999, 1, false);            // sentinel - never swept

        auto t0 = Clock::now();
        for (int rep = 0; rep < REPS; ++rep) {
            int qty = LEVELS;
            ob.matchBuy(qty, 1000 + LEVELS - 1);
            for (int i = 0; i < LEVELS; ++i)
                ob.addOrder(1000 + i, 1, false);
        }
        print_row("OrderBook    - sweep+refill (" + std::to_string(LEVELS) + " lvls)",
                  REPS, ns_since(t0));
    }
    {
        OrderBookMap ob;
        long long id = 0;
        for (int i = 0; i < LEVELS; ++i)
            ob.addOrder({id++, Side::Sell, 1000.0 + i, 1});
        ob.addOrder({id++, Side::Sell, 1999.0, 1});  // sentinel

        auto t0 = Clock::now();
        for (int rep = 0; rep < REPS; ++rep) {
            // Aggressive buy at price limit 1499 sweeps all LEVELS asks
            ob.addOrder({id++, Side::Buy, 1000.0 + LEVELS - 1, LEVELS});
            for (int i = 0; i < LEVELS; ++i)
                ob.addOrder({id++, Side::Sell, 1000.0 + i, 1});
        }
        print_row("OrderBookMap - sweep+refill (" + std::to_string(LEVELS) + " lvls)",
                  REPS, ns_since(t0));
    }
}

// ── Scenario 4: Cancel by ID ──────────────────────────────────────────────────
// removeOrder performs a linear scan over all price levels.
// OrderBook does not track orders by ID - cancellation is not supported.

static void bench_remove() {
    section("Scenario 4 - Cancel by ID  (N=" + std::to_string(N_REMOVE)
            + ") - OrderBookMap only");
    {
        OrderBookMap ob;
        for (int i = 0; i < N_REMOVE; ++i)
            ob.addOrder({(long long)i, Side::Buy, 100.0 + (i % 400), 10});

        auto t0 = Clock::now();
        for (int i = 0; i < N_REMOVE; ++i)
            ob.removeOrder((long long)i);
        print_row("OrderBookMap - removeOrder (linear scan)", N_REMOVE, ns_since(t0));
    }
    std::cout << "  OrderBook    - removeOrder - not supported (no ID tracking)\n";
}

// ── main ──────────────────────────────────────────────────────────────────────

int main() {
    std::cout
        << "\n"
        << "  ================================================================\n"
        << "    OrderBook (array+pool)  vs  OrderBookMap (std::map)\n"
        << "    Compile flag: -O2   |  Pool: " << MAX_ORDERS << " pre-allocated slots\n"
        << "  ================================================================\n";

    bench_passive();
    bench_immediate_match();
    bench_sweep();
    bench_remove();

    std::cout << "\n";
    return 0;
}
