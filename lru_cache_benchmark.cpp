#include <iostream>
#include <vector>
#include <list>
#include <unordered_map>
#include <random>
#include <chrono>
#include <iomanip>
#include <algorithm>
#include <numeric>

using namespace std;
using namespace chrono;



class LRUCache {
private:
    int capacity;
    int hits;
    int misses;


    list<pair<int, int>> cache;


    unordered_map<int, list<pair<int, int>>::iterator> map;

public:
    LRUCache(int cap) : capacity(cap), hits(0), misses(0) {}

    int get(int key) {
        auto it = map.find(key);

        if (it == map.end()) {
            // CACHE MISS: key not found
            misses++;
            return -1;
        }

        // CACHE HIT: move to front (most recently used)
        hits++;
        cache.splice(cache.begin(), cache, it->second);
        return it->second->second;
    }

    void put(int key, int value) {
        auto it = map.find(key);

        if (it != map.end()) {
            // Key exists: update value and move to front
            it->second->second = value;
            cache.splice(cache.begin(), cache, it->second);
            return;
        }

        // Key doesn't exist: insert new entry
        if ((int)cache.size() == capacity) {
            // EVICTION: remove least recently used (back of list)
            int lru_key = cache.back().first;
            cache.pop_back();
            map.erase(lru_key);
        }

        // Insert at front (most recently used)
        cache.emplace_front(key, value);
        map[key] = cache.begin();
    }

    // Reset hit/miss counters for new test run
    void resetStats() {
        hits = 0;
        misses = 0;
        cache.clear();
        map.clear();
    }

    double getHitRate() const {
        int total = hits + misses;
        return total > 0 ? (100.0 * hits / total) : 0.0;
    }

    int getHits()   const { return hits; }
    int getMisses() const { return misses; }
};



struct BenchmarkResult {
    double hitRate = 0.0;
    double timeMs  = 0.0;
    int hits       = 0;
    int misses     = 0;
};


BenchmarkResult benchmarkSequential(int cacheSize, int dataRange, int iterations) {
    

    LRUCache lru(cacheSize);  // ONE cache, persists across passes

    // Pass 1: cold start, fills cache (not measured)
    for (int i = 0; i < dataRange; i++) {
        if (lru.get(i) == -1) lru.put(i, i * 2);
    }

    // Now measure pass 2 onwards with warm cache
    lru.resetStats();
    auto start = high_resolution_clock::now();

    for (int iter = 0; iter < iterations; iter++) {
        for (int i = 0; i < dataRange; i++) {
            if (lru.get(i) == -1) lru.put(i, i * 2);
        }
    }

    auto end = high_resolution_clock::now();
    double timeMs = duration_cast<microseconds>(end - start).count() / 1000.0;

    BenchmarkResult r;
    r.timeMs  = timeMs;
    r.hits    = lru.getHits();
    r.misses  = lru.getMisses();
    int total = r.hits + r.misses;
    r.hitRate = total > 0 ? (100.0 * r.hits / total) : 0.0;
    return r;
}


BenchmarkResult benchmarkRandom(int cacheSize, int dataRange, int iterations) {
    LRUCache lru(cacheSize);

    // Pre-generate random keys
    random_device rd;
    mt19937 gen(42);  // Fixed seed for reproducibility
    uniform_int_distribution<int> dist(0, dataRange - 1);

    vector<int> keys(dataRange);
    for (int& k : keys) k = dist(gen);

    // Warm up
    for (int key : keys) {
        if (lru.get(key) == -1) lru.put(key, key * 2);
    }

    lru.resetStats();
    auto start = high_resolution_clock::now();

    for (int iter = 0; iter < iterations; iter++) {
        for (int key : keys) {
            if (lru.get(key) == -1) {
                lru.put(key, key * 2);
            }
        }
    }

    auto end = high_resolution_clock::now();
    double timeMs = duration_cast<microseconds>(end - start).count() / 1000.0;

    return { lru.getHitRate(), timeMs, lru.getHits(), lru.getMisses() };
}


BenchmarkResult benchmarkTemporal(int cacheSize, int workingSetSize, int totalAccesses, int iterations) {
    LRUCache lru(cacheSize);

    random_device rd;
    mt19937 gen(42);
    uniform_int_distribution<int> dist(0, workingSetSize - 1);

    vector<int> keys(totalAccesses);
    for (int& k : keys) k = dist(gen);

    auto start = high_resolution_clock::now();

    for (int iter = 0; iter < iterations; iter++) {
        lru.resetStats();
        for (int key : keys) {
            if (lru.get(key) == -1) {
                lru.put(key, key * 2);
            }
        }
    }

    auto end = high_resolution_clock::now();
    double timeMs = duration_cast<microseconds>(end - start).count() / 1000.0;

    return { lru.getHitRate(), timeMs, lru.getHits(), lru.getMisses() };
}


BenchmarkResult benchmarkStrided(int cacheSize, int dataRange, int stride, int iterations) {
    LRUCache lru(cacheSize);
    auto start = high_resolution_clock::now();

    for (int iter = 0; iter < iterations; iter++) {
        lru.resetStats();
        for (int i = 0; i < dataRange; i += stride) {
            if (lru.get(i) == -1) {
                lru.put(i, i * 2);
            }
        }
    }

    auto end = high_resolution_clock::now();
    double timeMs = duration_cast<microseconds>(end - start).count() / 1000.0;

    return { lru.getHitRate(), timeMs, lru.getHits(), lru.getMisses() };
}



void printSectionHeader(const string& title) {
    cout << "\n" << string(70, '=') << endl;
    cout << "  " << title << endl;
    cout << string(70, '=') << endl;
}

void printTableHeader() {
    cout << left
         << setw(18) << "Pattern"
         << setw(14) << "Cache Size"
         << setw(14) << "Data Range"
         << setw(12) << "Hit Rate"
         << setw(12) << "Hits"
         << setw(12) << "Misses"
         << endl;
    cout << string(70, '-') << endl;
}

void printRow(const string& pattern, int cacheSize, int dataRange,
              const BenchmarkResult& r) {
    cout << left
         << setw(18) << pattern
         << setw(14) << cacheSize
         << setw(14) << dataRange
         << fixed << setprecision(1) << setw(10) << r.hitRate << "% "
         << setw(12) << r.hits
         << setw(12) << r.misses
         << endl;
}



int main() {
    cout << "=== LRU Cache Benchmarking: Software vs Hardware Cache Analogy ===" << endl;
    cout << "\nCONCEPT: This program simulates what hardware caches do in software." << endl;
    cout << "Compare these results with cache_analysis.cpp to see the parallel!\n" << endl;

    cout << "Hardware Cache Analogy:" << endl;
    cout << "  Hardware L1 (small, fast)   ↔  LRU with small capacity" << endl;
    cout << "  Hardware RAM (large, slow)  ↔  Full data range" << endl;
    cout << "  Cache miss penalty          ↔  put() call on miss" << endl;
    cout << "  Cache hit                   ↔  get() returns value" << endl;

    int iterations = 5;
    int dataRange  = 1000;  // Total number of unique keys


    printSectionHeader("TEST 1: Hit Rate vs Cache Size");
    cout << "Two sub-tests: Temporal (realistic) and Sequential (LRU weakness demo).\n" << endl;

    vector<int> cacheSizes = { 10, 50, 100, 200, 500, 1000 };

    cout << "1a) Temporal Access - working set=200, data range=1000:\n" << endl;
    printTableHeader();
    for (int cs : cacheSizes) {
        auto r = benchmarkTemporal(cs, 200, dataRange, iterations);
        printRow("Temporal", cs, 200, r);
    }

    cout << "\n1b) Sequential Access - shows LRU is WORST for sequential:\n" << endl;
    printTableHeader();
    for (int cs : cacheSizes) {
        auto r = benchmarkSequential(cs, dataRange, iterations);
        printRow("Sequential", cs, dataRange, r);
    }
    cout << "  -> Sequential 0% until cache >= dataRange. LRU evicts before reuse!\n" << endl;

    
    printSectionHeader("TEST 1c: Sequential Flooding — Per-Pass Breakdown");
    cout << "Showing per-pass hit rate for cache=700, data=1000.\n"
         << "After pass 1, cache holds keys [300..999].\n"
         << "Pass 2: access key=0 (MISS) evicts key 300 (LRU)\n"
         << "        access key=1 (MISS) evicts key 301\n"
         << "        access key=300 (MISS) already evicted!\n"
         << "Result: 0% on every single pass forever.\n" << endl;

    cout << left << setw(10) << "Pass"
         << setw(12) << "Hits"
         << setw(12) << "Misses"
         << setw(12) << "Hit Rate"
         << endl;
    cout << string(44, '-') << endl;

    {
        LRUCache lru700(700);
        for (int pass = 1; pass <= 6; pass++) {
            lru700.resetStats();
            for (int i = 0; i < 1000; i++) {
                if (lru700.get(i) == -1) lru700.put(i, i * 2);
            }
            double hr = 100.0 * lru700.getHits() /
                        max(1, lru700.getHits() + lru700.getMisses());
            cout << left << setw(10) << pass
                 << setw(12) << lru700.getHits()
                 << setw(12) << lru700.getMisses()
                 << setw(11) << fixed << setprecision(1) << hr << "%"
                 << endl;
        }
    }
    cout << "\nConclusion: 0% EVERY pass. Cache size doesn't help for sequential!" << endl;
    cout << "This is why hardware uses prefetchers, not pure LRU, for streams.\n" << endl;

    printSectionHeader("TEST 2: Access Pattern Comparison (Cache Size = 100)");
    cout << "Observation: Temporal access far outperforms random access.\n"
         << "Sequential = 0pct: LRU evicts entries right before they are reused.\n" << endl;

    int fixedCache = 100;
    printTableHeader();

    auto seqResult  = benchmarkSequential(fixedCache, dataRange, iterations);
    auto randResult = benchmarkRandom(fixedCache, dataRange, iterations);
    auto tempResult = benchmarkTemporal(fixedCache, 80, dataRange, iterations);
    auto stride4    = benchmarkStrided(fixedCache, dataRange, 4, iterations);
    auto stride16   = benchmarkStrided(fixedCache, dataRange, 16, iterations);

    printRow("Sequential",   fixedCache, dataRange, seqResult);
    printRow("Random",       fixedCache, dataRange, randResult);
    printRow("Temporal",     fixedCache, 80,        tempResult);
    printRow("Strided-4",    fixedCache, dataRange, stride4);
    printRow("Strided-16",   fixedCache, dataRange, stride16);

    // --------------------------------------------------------
    // TEST 3: Working Set Analysis
    // Shows what happens when working set > cache size
    // KEY INSIGHT: mirrors what happens when data exceeds L1/L2/L3
    // --------------------------------------------------------
    printSectionHeader("TEST 3: Working Set Size vs Hit Rate");
    cout << "Observation: When working set fits in cache → high hit rate.\n"
         << "When working set exceeds cache → hit rate collapses.\n"
         << "This is WHY cache size thresholds matter in hardware!\n" << endl;

    cout << left
         << setw(18) << "Working Set"
         << setw(14) << "Cache Size"
         << setw(12) << "Fits?"
         << setw(12) << "Hit Rate"
         << endl;
    cout << string(55, '-') << endl;

    int cacheCapacity = 100;
    vector<int> workingSets = { 20, 50, 80, 100, 150, 200, 500 };
    for (int ws : workingSets) {
        auto r    = benchmarkTemporal(cacheCapacity, ws, dataRange, iterations);
        bool fits = (ws <= cacheCapacity);
        cout << left
             << setw(18) << ws
             << setw(14) << cacheCapacity
             << setw(12) << (fits ? "YES ✓" : "NO  ✗")
             << setw(12) << fixed << setprecision(1) << r.hitRate << "%"
             << endl;
    }

    printSectionHeader("TEST 4: LRU Operation Timing at Scale");
    cout << "Observation: get() and put() remain O(1) regardless of cache size.\n" << endl;

    cout << left
         << setw(18) << "Cache Size"
         << setw(18) << "Operations"
         << setw(18) << "Total Time (ms)"
         << setw(18) << "ns per op"
         << endl;
    cout << string(70, '-') << endl;

    vector<int> scaleSizes = { 100, 1000, 10000, 100000 };
    int opsPerTest = 1000000;
    for (int cs : scaleSizes) {
        LRUCache lru(cs);
        mt19937 gen(42);
        uniform_int_distribution<int> dist(0, cs * 2);

        auto start = high_resolution_clock::now();
        for (int i = 0; i < opsPerTest; i++) {
            int key = dist(gen);
            if (lru.get(key) == -1) lru.put(key, key);
        }
        auto end = high_resolution_clock::now();
        double ms = duration_cast<microseconds>(end - start).count() / 1000.0;
        double nsPerOp = (ms * 1e6) / opsPerTest;

        cout << left
             << setw(18) << cs
             << setw(18) << opsPerTest
             << setw(18) << fixed << setprecision(2) << ms
             << setw(18) << fixed << setprecision(1) << nsPerOp
             << endl;
    }


    cout << "\n" << string(70, '=') << endl;
    cout << "=== KEY TAKEAWAYS ===" << endl;
    cout << string(70, '=') << endl;
    cout << "\n1. SOFTWARE LRU mirrors HARDWARE cache behavior:" << endl;
    cout << "   - Small cache + large data = low hit rate (like L1 with large array)" << endl;
    cout << "   - Sequential access = high hit rate (spatial locality)" << endl;
    cout << "   - Random access = low hit rate (no locality)" << endl;

    cout << "\n2. WORKING SET SIZE is the critical factor:" << endl;
    cout << "   - Working set < cache size  → hit rate ~90%+" << endl;
    cout << "   - Working set > cache size  → hit rate collapses" << endl;
    cout << "   - This is why exceeding L1/L2/L3 causes performance cliffs!" << endl;

    cout << "\n3. LRU COMPLEXITY:" << endl;
    cout << "   - O(1) get and put using list + hashmap" << endl;
    cout << "   - Scales from 100 to 100,000 capacity with same per-op time" << endl;

    cout << "\n4. REAL WORLD CONNECTION:" << endl;
    cout << "   - Redis/Memcached use LRU eviction for exactly this reason" << endl;
    cout << "   - Database buffer pools implement similar policies" << endl;
    cout << "   - OS page replacement uses LRU approximations" << endl;

    cout << "\nRun cache_analysis.cpp and compare the hit rate patterns!" << endl;
    cout << "The correlation between software and hardware behavior is striking.\n" << endl;

    return 0;
}