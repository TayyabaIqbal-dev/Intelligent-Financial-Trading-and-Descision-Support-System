// =============================================================================
//  test_heap.cpp  -  unit tests for modules/Heap.h
//
//  Build & run from the project root:
//      g++ -std=c++17 -Wall -Wextra tests/test_heap.cpp -o tests/test_heap.exe
//      tests\test_heap.exe            (Windows)
//      ./tests/test_heap.exe          (Linux / macOS)
// =============================================================================
#include "../modules/Heap.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

static int g_passed = 0;
static int g_failed = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (cond) { ++g_passed; }                                            \
        else {                                                               \
            ++g_failed;                                                      \
            std::cout << "    FAIL  " << #cond << "  (line " << __LINE__     \
                      << ")\n";                                              \
        }                                                                    \
    } while (0)

static void section(const char* name) { std::cout << "[ RUN  ] " << name << "\n"; }

// Tiny deterministic random generator so results are reproducible everywhere.
static unsigned long long g_seed = 12345;
static int nextRand() {
    g_seed = g_seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return static_cast<int>((g_seed >> 33) % 100000);
}

// A realistic payload: a scheduled market event ordered by time.
struct Event {
    long long   time;
    std::string name;
    bool operator<(const Event& o) const { return time < o.time; }
};

// A symbol with its % move, used for Market Movers.
struct Mover {
    std::string symbol;
    double      changePct;
    bool operator<(const Mover& o) const { return changePct < o.changePct; }
};

// ---------------------------------------------------------------------------
static void testEmptyHeap() {
    section("empty heap behaviour");
    MinHeap<int> h;
    CHECK(h.empty());
    CHECK(h.size() == 0);
    bool threwTop = false, threwPop = false, threwAt = false;
    try { h.top(); } catch (const std::out_of_range&) { threwTop = true; }
    try { h.pop(); } catch (const std::out_of_range&) { threwPop = true; }
    try { h.at(0); } catch (const std::out_of_range&) { threwAt = true; }
    CHECK(threwTop);
    CHECK(threwPop);
    CHECK(threwAt);
}

static void testMinHeapOrdering() {
    section("MinHeap pops in ascending order");
    MinHeap<int> h;
    int in[] = {50, 20, 70, 10, 90, 30, 60, 40, 80, 5};
    for (int x : in) h.push(x);
    CHECK(h.size() == 10);
    CHECK(h.top() == 5);
    CHECK(h.isValidHeap());
    int prev = -1;
    bool sorted = true;
    while (!h.empty()) {
        int v = h.pop();
        if (v < prev) sorted = false;
        prev = v;
    }
    CHECK(sorted);
}

static void testMaxHeapOrdering() {
    section("MaxHeap pops in descending order");
    MaxHeap<int> h;
    int in[] = {50, 20, 70, 10, 90, 30, 60, 40, 80, 5};
    for (int x : in) h.push(x);
    CHECK(h.top() == 90);
    CHECK(h.isValidHeap());
    int prev = 1 << 30;
    bool sorted = true;
    while (!h.empty()) {
        int v = h.pop();
        if (v > prev) sorted = false;
        prev = v;
    }
    CHECK(sorted);
}

static void testDuplicates() {
    section("duplicates are kept");
    MinHeap<int> h;
    for (int i = 0; i < 5; ++i) h.push(7);
    h.push(3);
    CHECK(h.size() == 6);
    CHECK(h.pop() == 3);
    int sevens = 0;
    while (!h.empty()) { if (h.pop() == 7) ++sevens; }
    CHECK(sevens == 5);
}

static void testGrowth() {
    section("array grows past initial capacity");
    MinHeap<int> h(2);
    CHECK(h.capacity() == 2);
    for (int i = 1000; i >= 1; --i) h.push(i);
    CHECK(h.size() == 1000);
    CHECK(h.capacity() >= 1000);
    CHECK(h.isValidHeap());
    CHECK(h.top() == 1);
}

static void testHeapSortAgainstStd() {
    section("heap sort equals std::sort on 20000 random values");
    std::vector<int> ref;
    MinHeap<int> h;
    for (int i = 0; i < 20000; ++i) {
        int v = nextRand();
        ref.push_back(v);
        h.push(v);
    }
    std::sort(ref.begin(), ref.end());
    bool same = true;
    for (std::size_t i = 0; i < ref.size(); ++i) {
        if (h.pop() != ref[i]) { same = false; break; }
    }
    CHECK(same);
    CHECK(h.empty());
}

static void testBuildFrom() {
    section("buildFrom (Floyd, O(n)) creates a valid heap");
    int arr[] = {9, 4, 7, 1, 8, 2, 6, 3, 5, 0};
    MinHeap<int> h;
    h.buildFrom(arr, 10);
    CHECK(h.size() == 10);
    CHECK(h.isValidHeap());
    CHECK(h.top() == 0);
    for (int expected = 0; expected < 10; ++expected) CHECK(h.pop() == expected);

    // empty and single element edge cases
    h.buildFrom(arr, 0);
    CHECK(h.empty());
    h.buildFrom(arr, 1);
    CHECK(h.size() == 1 && h.top() == 9);
}

static void testReplaceTop() {
    section("replaceTop swaps the root and restores order");
    MinHeap<int> h;
    int in[] = {10, 20, 30, 40, 50};
    for (int x : in) h.push(x);
    int old = h.replaceTop(35);
    CHECK(old == 10);
    CHECK(h.isValidHeap());
    CHECK(h.top() == 20);
    CHECK(h.size() == 5);
}

static void testCopyAndMove() {
    section("copy / move semantics");
    MinHeap<int> a;
    for (int i = 10; i >= 1; --i) a.push(i);
    MinHeap<int> b(a);            // copy constructor
    a.pop();
    CHECK(b.size() == 10 && b.top() == 1);
    CHECK(a.size() == 9 && a.top() == 2);

    MinHeap<int> c;
    c = b;                        // copy assignment
    b.clear();
    CHECK(c.size() == 10 && c.isValidHeap());

    MinHeap<int> d(std::move(c)); // move constructor
    CHECK(d.size() == 10 && d.top() == 1);
}

static void testEventScheduler() {
    section("MinHeap as event scheduler (struct payload)");
    MinHeap<Event> q;
    q.push(Event{300, "candle close"});
    q.push(Event{100, "order arrival"});
    q.push(Event{200, "news shock"});
    q.push(Event{50,  "order arrival #0"});
    CHECK(q.pop().name == "order arrival #0");
    CHECK(q.pop().name == "order arrival");
    CHECK(q.pop().name == "news shock");
    CHECK(q.pop().name == "candle close");
    CHECK(q.empty());
}

static void testMostTradedMaxHeap() {
    section("MaxHeap as most-traded symbols (struct payload)");
    MaxHeap<Mover> h;
    h.push(Mover{"AAPL", 1.2});
    h.push(Mover{"TSLA", -4.8});
    h.push(Mover{"NVDA", 6.1});
    h.push(Mover{"MSFT", 0.4});
    CHECK(h.top().symbol == "NVDA");
}

static void testTopK() {
    section("TopK keeps the k biggest movers from 50 symbols");
    TopK<Mover> tk(5);
    std::vector<Mover> all;
    for (int i = 0; i < 50; ++i) {
        double pct = (nextRand() % 2000) / 100.0 - 10.0;  // -10.00 .. +9.99
        Mover m{"SYM" + std::to_string(i), pct};
        all.push_back(m);
        tk.offer(m);
    }
    CHECK(tk.size() == 5);

    std::sort(all.begin(), all.end(),
              [](const Mover& a, const Mover& b) { return b.changePct < a.changePct; });

    Mover out[5];
    tk.toSortedDescending(out);
    bool match = true;
    for (int i = 0; i < 5; ++i)
        if (out[i].changePct != all[i].changePct) match = false;
    CHECK(match);

    TopK<int> zero(0);
    zero.offer(5);
    CHECK(zero.size() == 0);

    TopK<int> few(10);       // fewer items than k
    few.offer(3); few.offer(9);
    int two[2];
    few.toSortedDescending(two);
    CHECK(few.size() == 2 && two[0] == 9 && two[1] == 3);
}

static void testStatsAndXRay() {
    section("comparison / swap counters and at() for X-Ray overlay");
    MinHeap<int> h;
    h.resetStats();
    CHECK(h.comparisons() == 0 && h.swaps() == 0);
    h.push(5); h.push(3); h.push(1);   // each push bubbles up
    CHECK(h.comparisons() > 0);
    CHECK(h.swaps() > 0);
    CHECK(h.at(0) == 1);
    CHECK(MinHeap<int>::parentIndex(5) == 2);
    CHECK(MinHeap<int>::leftIndex(2)   == 5);
    CHECK(MinHeap<int>::rightIndex(2)  == 6);
}

int main() {
    std::cout << "=== Heap.h test suite ===\n";
    testEmptyHeap();
    testMinHeapOrdering();
    testMaxHeapOrdering();
    testDuplicates();
    testGrowth();
    testHeapSortAgainstStd();
    testBuildFrom();
    testReplaceTop();
    testCopyAndMove();
    testEventScheduler();
    testMostTradedMaxHeap();
    testTopK();
    testStatsAndXRay();

    std::cout << "\n=== " << g_passed << " checks passed, " << g_failed
              << " failed ===\n";
    std::cout << (g_failed == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
    return g_failed == 0 ? 0 : 1;
}