#include <iostream>
#include <vector>
#include <functional>
#include <cstdint>
#include <thread>
#include <chrono>
#include <iomanip>
#include <atomic>
#include <numeric>

using namespace std;
using namespace chrono;

const int ITERATIONS = 200'000'000;
const size_t CACHE_LINE = 64;

struct BadCounters {
    volatile int counter1;
    volatile int counter2;
};

struct GoodCounters {
    alignas(64) volatile int counter1;
    alignas(64) volatile int counter2;
};

struct PaddedCounters {
    volatile int counter1;
    char padding[60];
    volatile int counter2;
};

void incrementBad(BadCounters& counters, int threadId) {
    volatile int& counter = (threadId == 0) ? counters.counter1 : counters.counter2;
    for (int i = 0; i < ITERATIONS; i++) counter++;
}

void incrementGood(GoodCounters& counters, int threadId) {
    volatile int& counter = (threadId == 0) ? counters.counter1 : counters.counter2;
    for (int i = 0; i < ITERATIONS; i++) counter++;
}

void incrementPadded(PaddedCounters& counters, int threadId) {
    volatile int& counter = (threadId == 0) ? counters.counter1 : counters.counter2;
    for (int i = 0; i < ITERATIONS; i++) counter++;
}

void incrementBaseline(volatile int& counter) {
    for (int i = 0; i < ITERATIONS * 2; i++) counter++;
}

double measureBad() {
    BadCounters counters = {0, 0};
    auto start = high_resolution_clock::now();
    thread t1(incrementBad, ref(counters), 0);
    thread t2(incrementBad, ref(counters), 1);
    t1.join(); t2.join();
    return duration_cast<milliseconds>(high_resolution_clock::now() - start).count();
}

double measureGood() {
    GoodCounters counters; counters.counter1 = 0; counters.counter2 = 0;
    auto start = high_resolution_clock::now();
    thread t1(incrementGood, ref(counters), 0);
    thread t2(incrementGood, ref(counters), 1);
    t1.join(); t2.join();
    return duration_cast<milliseconds>(high_resolution_clock::now() - start).count();
}

double measurePadded() {
    PaddedCounters counters = {0, {}, 0};
    auto start = high_resolution_clock::now();
    thread t1(incrementPadded, ref(counters), 0);
    thread t2(incrementPadded, ref(counters), 1);
    t1.join(); t2.join();
    return duration_cast<milliseconds>(high_resolution_clock::now() - start).count();
}

double measureBaseline() {
    volatile int counter = 0;
    auto start = high_resolution_clock::now();
    incrementBaseline(counter);
    return duration_cast<milliseconds>(high_resolution_clock::now() - start).count();
}

void showMemoryLayout() {
    cout << "\n=== MEMORY LAYOUT VISUALIZATION ===" << endl;
    BadCounters bad = {0, 0};
    GoodCounters good; good.counter1 = good.counter2 = 0;
    PaddedCounters padded = {0, {}, 0};

    auto sameLine = [](const volatile void* a, const volatile void* b) {
        return ((uintptr_t)a / CACHE_LINE) == ((uintptr_t)b / CACHE_LINE);
    };

    cout << "\nBAD Layout:" << endl;
    cout << "  counter1 @ " << (void*)&bad.counter1 << endl;
    cout << "  counter2 @ " << (void*)&bad.counter2 << endl;
    cout << "  Gap: " << (char*)&bad.counter2 - (char*)&bad.counter1 << " bytes" << endl;
    cout << "  Same cache line? " << (sameLine(&bad.counter1, &bad.counter2) ? "YES <- PROBLEM!" : "NO") << endl;

    cout << "\nGOOD Layout (alignas(64)):" << endl;
    cout << "  counter1 @ " << (void*)&good.counter1 << endl;
    cout << "  counter2 @ " << (void*)&good.counter2 << endl;
    cout << "  Gap: " << (char*)&good.counter2 - (char*)&good.counter1 << " bytes" << endl;
    cout << "  Same cache line? " << (sameLine(&good.counter1, &good.counter2) ? "YES" : "NO <- FIXED!") << endl;

    cout << "\nPADDED Layout:" << endl;
    cout << "  counter1 @ " << (void*)&padded.counter1 << endl;
    cout << "  counter2 @ " << (void*)&padded.counter2 << endl;
    cout << "  Gap: " << (char*)&padded.counter2 - (char*)&padded.counter1 << " bytes" << endl;
    cout << "  Same cache line? " << (sameLine(&padded.counter1, &padded.counter2) ? "YES" : "NO <- FIXED!") << endl;
}

void showDiagram() {
    cout << "\n=== WHAT HAPPENS IN HARDWARE (MESI Protocol) ===" << endl;
    cout << R"(
FALSE SHARING (Bad):
  Core 1                          Core 2
  +----------+                    +----------+
  | L1 Cache |                    | L1 Cache |
  | [c1][c2] | <-- same line -->  | [c1][c2] |
  +----------+                    +----------+
    Core 1 writes c1 -> MODIFIED -> INVALIDATE sent to Core 2
    Core 2's copy becomes INVALID -> must reload (40-200 cycles!)
    Core 2 writes c2 -> same thing happens to Core 1
    Ping-pong repeats 200 million times = SLOW

NO FALSE SHARING (Good):
  Core 1                          Core 2
  +----------+                    +----------+
  | L1 Cache |                    | L1 Cache |
  |   [c1]   |                    |   [c2]   |
  +----------+                    +----------+
    Core 1 writes c1 -> only its own line modified
    Core 2 completely unaffected -> both run at full speed = FAST
)";
}

int main() {
    cout << "=== False Sharing: Cache Line Contention in Multithreaded Code ===" << endl;
    cout << "\nCPU Cores     : " << thread::hardware_concurrency() << endl;
    cout << "Cache line    : " << CACHE_LINE << " bytes" << endl;
    cout << "Iterations    : " << ITERATIONS << " per thread" << endl;
    cout << "Note: volatile counters prevent compiler from optimizing loops away" << endl;

    showDiagram();
    showMemoryLayout();

    cout << "\n=== BENCHMARK RESULTS ===" << endl;
    cout << "Running each scenario 3 times...\n" << endl;

    int runs = 3;
    double baselineTotal=0, badTotal=0, goodTotal=0, paddedTotal=0;
    for (int i = 0; i < runs; i++) baselineTotal += measureBaseline();
    for (int i = 0; i < runs; i++) badTotal     += measureBad();
    for (int i = 0; i < runs; i++) goodTotal    += measureGood();
    for (int i = 0; i < runs; i++) paddedTotal  += measurePadded();

    double baselineAvg = baselineTotal / runs;
    double badAvg      = badTotal      / runs;
    double goodAvg     = goodTotal     / runs;
    double paddedAvg   = paddedTotal   / runs;

    cout << string(70, '=') << endl;
    cout << left  << setw(30) << "Scenario"
         << right << setw(12) << "Time (ms)"
         << setw(16) << "vs Baseline"
         << endl;
    cout << string(70, '-') << endl;

    cout << left  << setw(30) << "Single Thread (baseline)"
         << right << setw(12) << fixed << setprecision(1) << baselineAvg
         << setw(16) << "1.00x"
         << endl;
    cout << left  << setw(30) << "False Sharing (BAD)"
         << right << setw(12) << fixed << setprecision(1) << badAvg
         << setw(15) << fixed << setprecision(2) << (badAvg/baselineAvg) << "x"
         << endl;
    cout << left  << setw(30) << "alignas(64) fix (GOOD)"
         << right << setw(12) << fixed << setprecision(1) << goodAvg
         << setw(15) << fixed << setprecision(2) << (goodAvg/baselineAvg) << "x"
         << endl;
    cout << left  << setw(30) << "Manual padding fix (GOOD)"
         << right << setw(12) << fixed << setprecision(1) << paddedAvg
         << setw(15) << fixed << setprecision(2) << (paddedAvg/baselineAvg) << "x"
         << endl;
    cout << string(70, '=') << endl;

    cout << "\nSpeedup: alignas(64) vs false sharing = "
         << fixed << setprecision(2) << (badAvg/goodAvg) << "x faster" << endl;
    cout << "Speedup: padding     vs false sharing = "
         << fixed << setprecision(2) << (badAvg/paddedAvg) << "x faster" << endl;

    cout << "\n=== INTERPRETATION ===" << endl;
    if (badAvg > goodAvg * 1.5) {
        cout << "SUCCESS: False sharing effect clearly visible." << endl;
        cout << "  False sharing is " << fixed << setprecision(1)
             << (badAvg/goodAvg) << "x slower than the fixed version." << endl;
    } else {
        cout << "NOTE: Effect may be reduced on this machine." << endl;
        cout << "  Likely reason: threads scheduled on same physical core." << endl;
        cout << "  On Linux, use: taskset -c 0 ... to pin threads to separate cores." << endl;
        cout << "  The memory layout difference is still verified above." << endl;
    }

    cout << "\n=== KEY INSIGHTS ===" << endl;
    cout << "\n1. FALSE SHARING IS INVISIBLE IN CODE" << endl;
    cout << "   Threads never touch the same variable." << endl;
    cout << "   No data race, no logical bug - just silent slowdown." << endl;
    cout << "\n2. ROOT CAUSE: MESI Protocol" << endl;
    cout << "   Every write to a shared cache line triggers INVALIDATE" << endl;
    cout << "   across all cores. Reload costs 40-200 cycles each time." << endl;
    cout << "\n3. TWO FIXES, SAME PRINCIPLE" << endl;
    cout << "   alignas(64)    - modern C++, clean, recommended" << endl;
    cout << "   Manual padding - explicit, portable, old-school" << endl;
    cout << "\n4. REAL WORLD EXAMPLES" << endl;
    cout << "   Java LongAdder    - uses @Contended (same as alignas)" << endl;
    cout << "   Linux kernel      - __cacheline_aligned on hot structs" << endl;
    cout << "   LMAX Disruptor    - 25M msg/sec built around this fix" << endl;

    return 0;
}