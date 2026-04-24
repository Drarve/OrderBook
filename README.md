# OrderBook

A C++20 order matching engine with two complementary implementations: a high-performance array-based engine and a readable map-based engine.

---

## Overview

An **order book** is the core data structure of any financial exchange. It maintains all resting buy (bid) and sell (ask) orders at each price level, and matches incoming orders against them.

This project provides two implementations with the same conceptual behavior but different trade-offs:

| | `OrderBook` | `OrderBookMap` |
|---|---|---|
| Price type | `int` (ticks) | `double` |
| Storage | Fixed-size array + memory pool | `std::map` |
| Order removal by ID | No | Yes |
| Best level access | O(1) | O(1) amortized |
| Insert/match | O(1) | O(log n) |
| Memory | Pre-allocated (fixed) | Dynamic |
| Use case | Low-latency / HFT | Readable / flexible |

---

## Project Structure

```
OrderBook/
├── include/
│   ├── OrderBook.h       # Array-based engine header
│   ├── OrderBookMap.h    # Map-based engine header
│   └── OrderPool.h       # Memory pool for OrderBook
├── src/
│   ├── OrderBook.cpp     # Array-based engine implementation
│   ├── OrderBookMap.cpp  # Map-based engine implementation
│   ├── benchmark.cpp     # Performance benchmarks (4 scenarios)
│   ├── main.cpp          # Entry point
│   └── test.cpp          # Unit tests (32 tests, custom framework)
├── CMakeLists.txt
├── run_benchmarks.sh     # Build and run benchmarks (-O2)
└── run_tests.sh          # Build, run tests, and show coverage
```

---

## Implementation Details

### OrderBook — array-based engine

Designed for maximum throughput with integer prices in the range `[1, 19999]`.

**Core data structures:**
- `bids_[MAX_PRICE]` / `asks_[MAX_PRICE]` — fixed-size arrays of price levels, each holding the head/tail of a linked-list of orders
- `best_bid_` / `best_ask_` — cached best prices, updated incrementally
- `pool_` — an `OrderPool` that pre-allocates 1,000,000 `Order` objects; allocate/deallocate in O(1)

**Matching logic (`addOrder`):**
1. Validate price (1–19999) and quantity (> 0)
2. Attempt immediate matching against the opposite side
3. If quantity remains, insert the residual order at its price level
4. Update `best_bid_` / `best_ask_` if necessary

```cpp
OrderBook ob;

ob.addOrder(100, 10, false);   // Sell 10 @ 100 (ask)
int rem = ob.addOrder(100, 5, true);  // Buy 5 @ 100 → fully matched
// rem == 0, ask still has qty=5

ob.matchBuy(qty, price_limit); // Match a buy order across price levels
ob.matchSell(qty, price_limit);
```

**Public API:**

| Method | Description |
|---|---|
| `int addOrder(int price, int qty, bool is_buy)` | Add an order; returns remaining unmatched qty (0 if inserted) |
| `void matchBuy(int& qty, int price_limit)` | Match a buy against available asks up to `price_limit` |
| `void matchSell(int& qty, int price_limit)` | Match a sell against available bids down to `price_limit` |
| `int getBestBidPrice() const` | Highest resting bid price (0 if none) |
| `int getBestAskPrice() const` | Lowest resting ask price (0 if none) |
| `bool hasBids() const` | True if any bid exists |
| `bool hasAsks() const` | True if any ask exists |

---

### OrderBookMap — map-based engine

Designed for readability and flexibility. Uses `double` prices and supports order cancellation by ID.

**Core data structures:**
- `bids_` — `std::map<double, vector<OrderM>>`, best bid at `rbegin()`
- `asks_` — `std::map<double, vector<OrderM>>`, best ask at `begin()`
- Orders within a price level are stored in a `vector` and processed FIFO

**Order struct:**
```cpp
enum class Side { Buy, Sell };

struct OrderM {
    long long id;
    Side      side;
    double    price;
    int       quantity;
};
```

**Usage:**
```cpp
OrderBookMap ob;

ob.addOrder({1, Side::Sell, 100.0, 10}); // Sell 10 @ 100
ob.addOrder({2, Side::Buy,  100.0,  5}); // Buy  5 @ 100 → matched, ask residual qty=5

ob.removeOrder(1); // Cancel order by ID
```

**Public API:**

| Method | Description |
|---|---|
| `void addOrder(const OrderM& order)` | Add an order; matched immediately if possible |
| `void removeOrder(long long id)` | Cancel a resting order by ID |
| `double getBestBid() const` | Highest resting bid price (0.0 if none) |
| `double getBestAsk() const` | Lowest resting ask price (0.0 if none) |
| `int getTotalBidsCount() const` | Total number of resting bid orders |
| `int getTotalAsksCount() const` | Total number of resting ask orders |

---

### OrderPool — memory pool

Provides O(1) allocation and deallocation for `Order` objects used by `OrderBook`, avoiding per-order `new`/`delete`.

Pre-allocates an array of `MAX_ORDERS = 1,000,000` orders as a free list. The pool is non-copyable.

---

## Matching Rules

Both implementations follow the same rules:

1. **Price priority** — buy orders match against the lowest available ask; sell orders match against the highest available bid.
2. **FIFO within a price level** — orders at the same price are matched in arrival order.
3. **Immediate matching** — when an order is added, it is matched against the opposite side before any residual is inserted.
4. **Price limit respected** — `matchBuy` only matches if `best_ask <= price_limit`; `matchSell` only if `best_bid >= price_limit`.

---

## Running the Benchmarks

```bash
bash run_benchmarks.sh
```

This script compiles `src/benchmark.cpp` with `-O2` and runs all four scenarios. The pool pre-allocates 1,000,000 `Order` slots at construction — `OrderBook` is never recreated inside a timed loop to avoid measuring allocation cost.

### Scenarios

**Scenario 1 — Passive inserts** (`N=300,000`, 400 distinct prices, no matching)

Bids at prices `[100..499]`, asks at `[600..999]` — the spread never crosses. Measures raw insert throughput with no matching overhead.

**Scenario 2 — Immediate full match** (`N=500,000` ask+buy pairs)

Each iteration adds one ask then one buy at the same price (`@ 1000`). Both are fully matched and the pool stays empty after each pair.

**Scenario 3 — Multi-level sweep** (`500` levels/sweep × `2,000` reps)

Pre-fills 500 ask levels at prices `[1000..1499]` plus a sentinel ask at `1999` (caps the linear `recalcAsk` scan in `OrderBook`). Each rep sweeps all 500 levels then refills them. One "op" = one full sweep.

**Scenario 4 — Cancel by ID** (`N=10,000`) — `OrderBookMap` only

Fills the book with 10,000 bids across 400 price levels, then cancels them all by ID. `removeOrder` performs a linear scan; `OrderBook` does not support cancellation (no ID tracking).

### Results

```
  ================================================================
    OrderBook (array+pool)  vs  OrderBookMap (std::map)
    Compile flag: -O2   |  Pool: 1000000 pre-allocated slots
  ================================================================

  -- Scenario 1 - Passive inserts  (N=300000, no matching, 400 distinct prices)
                                                               ops      ns/op       Mops/s
  ------------------------------------------------------------------------------------------
  OrderBook    - addOrder bid                               300000        3.8       264.11
  OrderBook    - addOrder ask                               300000        3.8       263.39
  OrderBookMap - addOrder bid                               300000       86.4        11.58
  OrderBookMap - addOrder ask                               300000       89.6        11.16

  -- Scenario 2 - Immediate full match  (N=500000 ask+buy pairs)
                                                               ops      ns/op       Mops/s
  ------------------------------------------------------------------------------------------
  OrderBook    - ask+buy pair @ 1000                        500000     5435.1         0.18
  OrderBookMap - ask+buy pair @ 1000.0                      500000       82.2        12.17

  -- Scenario 3 - Multi-level sweep  (500 levels/sweep x 2000 reps)
                                                               ops      ns/op       Mops/s
  ------------------------------------------------------------------------------------------
  OrderBook    - sweep+refill (500 lvls)                      2000     3038.7         0.33
  OrderBookMap - sweep+refill (500 lvls)                      2000    56271.0         0.02

  -- Scenario 4 - Cancel by ID  (N=10000) - OrderBookMap only
                                                               ops      ns/op       Mops/s
  ------------------------------------------------------------------------------------------
  OrderBookMap - removeOrder (linear scan)                   10000     1509.6         0.66
  OrderBook    - removeOrder - not supported (no ID tracking)
```

### Key takeaways

| Scenario | `OrderBook` | `OrderBookMap` | Winner |
|---|---|---|---|
| Passive insert | 3.8 ns/op (264 Mops/s) | 87 ns/op (11 Mops/s) | **`OrderBook` ~23×** |
| Immediate match | 5435 ns/op (0.18 Mops/s) | 82 ns/op (12 Mops/s) | **`OrderBookMap` ~66×** |
| Multi-level sweep | 3039 ns/op (0.33 Mops/s) | 56271 ns/op (0.02 Mops/s) | **`OrderBook` ~19×** |
| Cancel by ID | not supported | 1510 ns/op (0.66 Mops/s) | — |

**Passive inserts and sweeps: `OrderBook` wins clearly.** O(1) array indexing and pool allocation avoid any heap or tree overhead — ~23× faster on inserts, ~19× faster on multi-level sweeps.

**Immediate match: `OrderBookMap` wins unexpectedly (~66×).** `OrderBook`'s `matchBuy` triggers `recalcAsk`, which performs a linear scan over the `asks_` array to find the next non-empty price level. With a single ask at price 1000 and `MAX_PRICE = 20000`, this scan traverses ~19,000 empty slots after each match — dominating the measured time. `OrderBookMap` avoids this entirely since `std::map` only stores populated levels, and `begin()` is O(1).

> This reveals a known limitation of the array-based design: `recalcAsk`/`recalcBid` are O(MAX_PRICE) in the worst case. In a real HFT context this would be mitigated by keeping prices clustered in a narrow band, or by maintaining a sorted index of active levels.

---

## Build

The project uses CMake 3.20+ and C++20. Open it in CLion, or build from the command line using the bundled toolchain.

---

## Running the Tests

```bash
bash run_tests.sh
```

This script:
1. Compiles `src/test.cpp` with GCC coverage instrumentation (`--coverage`)
2. Runs all 32 unit tests
3. Reports the pass rate
4. Reports line coverage per source file (project files only) and the overall project total

**Expected output:**
```
━━━━ OrderBook (prix entiers) ━━━━
  [ RUN ] OrderBook :: livre vide
  [ OK ] OrderBook :: livre vide
  ...

══════════════════════════════════
  Résultat : 32/32 tests passés
  Tous les tests sont VERTS ✓
══════════════════════════════════

Pass rate : 32/32 (100.0%)

━━━━ Code coverage ━━━━
  src/OrderBook.cpp                   Lines executed:100.00% of 63
  include/OrderPool.h                 Lines executed:100.00% of 15
  src/OrderBookMap.cpp                Lines executed:100.00% of 68
  src/test.cpp                        Lines executed:98.00% of 401
  include/OrderBookMap.h              Lines executed:100.00% of 1
  include/OrderBook.h                 Lines executed:100.00% of 4

Project total : 98.55% of 552 lines
```

### Test coverage

| Suite | Tests | Coverage |
|---|---|---|
| `OrderBook` (integer prices) | 17 | 100% |
| `OrderBookMap` (double prices) | 15 | 100% |
| **Total** | **32** | **98.55%** |

Scenarios covered: empty book, invalid orders, bid/ask insertion, no-cross guard, full match, partial match, multi-level sweep, price-limit enforcement, best-price recalculation, FIFO ordering, order cancellation.
