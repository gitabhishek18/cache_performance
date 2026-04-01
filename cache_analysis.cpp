#include <iostream>
#include <vector>
#include <random>
#include <chrono>
#include <algorithm>
#include <iomanip>
#include <cstring>

using namespace std;
using namespace chrono;


const size_t CACHE_LINE_SIZE = 64;


class CacheAnalyzer {
private:
    vector<int> data;
    size_t size;
    
public:
    CacheAnalyzer(size_t arraySize) : size(arraySize) {
        data.resize(arraySize);
        // Initialize with sequential values
        for (size_t i = 0; i < arraySize; i++) {
            data[i] = i;
        }
    }
    
    
    double measureSequentialAccess(int iterations) {
        long long sum = 0;
        
        auto start = high_resolution_clock::now();
        
        for (int iter = 0; iter < iterations; iter++) {
            for (size_t i = 0; i < size; i++) {
                sum += data[i];  // Access elements in order
            }
        }
        
        auto end = high_resolution_clock::now();
        auto duration = duration_cast<microseconds>(end - start).count();
        
        if (sum == 0) cout << "";
        
        return duration / 1000.0;  // Return milliseconds
    }
    
    
    double measureRandomAccess(int iterations) {
        vector<size_t> indices(size);
        for (size_t i = 0; i < size; i++) {
            indices[i] = i;
        }
        
        random_device rd;
        mt19937 gen(rd());
        shuffle(indices.begin(), indices.end(), gen);
        
        long long sum = 0;
        
        auto start = high_resolution_clock::now();
        
        for (int iter = 0; iter < iterations; iter++) {
            for (size_t i = 0; i < size; i++) {
                sum += data[indices[i]];  // Access elements randomly
            }
        }
        
        auto end = high_resolution_clock::now();
        auto duration = duration_cast<microseconds>(end - start).count();
        
        if (sum == 0) cout << "";
        
        return duration / 1000.0;
    }
    
    
    double measureStridedAccess(int stride, int iterations) {
        long long sum = 0;
        
        auto start = high_resolution_clock::now();
        
        for (int iter = 0; iter < iterations; iter++) {
            for (size_t i = 0; i < size; i += stride) {
                sum += data[i];  // Access every 'stride' elements
            }
        }
        
        auto end = high_resolution_clock::now();
        auto duration = duration_cast<microseconds>(end - start).count();
        
        if (sum == 0) cout << "";
        
        return duration / 1000.0;
    }
    
    
    double getSizeKB() const {
        return (size * sizeof(int)) / 1024.0;
    }
};


void printRow(const string& pattern, double sizeKB, double timeMs, double baseline) {
    double slowdown = (baseline > 0) ? (timeMs / baseline) : 1.0;
    
    cout << left << setw(15) << pattern 
         << right << setw(12) << fixed << setprecision(2) << sizeKB 
         << setw(15) << fixed << setprecision(3) << timeMs
         << setw(15) << fixed << setprecision(2) << slowdown << "x"
         << endl;
}


void printHeader() {
    cout << "\n" << string(60, '=') << endl;
    cout << left << setw(15) << "Pattern" 
         << right << setw(12) << "Size (KB)" 
         << setw(15) << "Time (ms)"
         << setw(15) << "Slowdown"
         << endl;
    cout << string(60, '-') << endl;
}

int main() {
    cout << "=== CPU Cache Performance Analysis ===\n" << endl;
    cout << "This program demonstrates how memory access patterns affect performance." << endl;
    cout << "We'll test different array sizes to see cache level transitions:\n" << endl;
    
    cout << "Typical Cache Hierarchy:" << endl;
    cout << "  L1 Cache: ~32-64 KB   (fastest, ~4 cycles)" << endl;
    cout << "  L2 Cache: ~256-512 KB (fast, ~12 cycles)" << endl;
    cout << "  L3 Cache: ~2-16 MB    (slower, ~40 cycles)" << endl;
    cout << "  RAM:      unlimited   (slowest, ~200+ cycles)" << endl;
    
    vector<size_t> sizes = {
        4 * 1024,        // 16 KB  - fits in L1
        16 * 1024,       // 64 KB  - fits in L1
        64 * 1024,       // 256 KB - fits in L2
        256 * 1024,      // 1 MB   - fits in L3
        1024 * 1024,     // 4 MB   - fits in L3
        4 * 1024 * 1024, // 16 MB  - might spill to RAM
        8 * 1024 * 1024  // 32 MB  - definitely in RAM
    };
    
    int iterations = 100;  // Number of times to repeat each test
    
    printHeader();
    
    double sequentialBaseline = 0;
    
    for (size_t arraySize : sizes) {
        CacheAnalyzer analyzer(arraySize);
        
        // Measure different access patterns
        double seqTime = analyzer.measureSequentialAccess(iterations);
        double randTime = analyzer.measureRandomAccess(iterations);
        double stride8Time = analyzer.measureStridedAccess(8, iterations);
        double stride64Time = analyzer.measureStridedAccess(64, iterations);
        
        if (sequentialBaseline == 0) {
            sequentialBaseline = seqTime;
        }
        
        // Print results
        printRow("Sequential", analyzer.getSizeKB(), seqTime, sequentialBaseline);
        printRow("Random", analyzer.getSizeKB(), randTime, sequentialBaseline);
        printRow("Stride-8", analyzer.getSizeKB(), stride8Time, sequentialBaseline);
        printRow("Stride-64", analyzer.getSizeKB(), stride64Time, sequentialBaseline);
        cout << string(60, '-') << endl;
    }
    
    cout << "\n=== Key Observations ===\n" << endl;
    cout << "1. Sequential access is fastest due to spatial locality and prefetching" << endl;
    cout << "2. Random access is slowest due to cache misses and unpredictability" << endl;
    cout << "3. Performance degrades as data size exceeds cache levels" << endl;
    cout << "4. Larger strides waste cache line capacity, reducing efficiency" << endl;
    cout << "5. You should see 5-10x or more slowdown for random vs sequential!" << endl;
    
    return 0;
}
