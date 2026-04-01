#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>

using namespace std;
using namespace chrono;



class MatrixCacheAnalyzer {
private:
    vector<vector<int>> matrix;
    size_t rows, cols;
    
public:
    MatrixCacheAnalyzer(size_t r, size_t c) : rows(r), cols(c) {
        // Initialize matrix
        matrix.resize(rows, vector<int>(cols));
        for (size_t i = 0; i < rows; i++) {
            for (size_t j = 0; j < cols; j++) {
                matrix[i][j] = i * cols + j;
            }
        }
    }
    

    double measureRowMajor(int iterations) {
        long long sum = 0;
        
        auto start = high_resolution_clock::now();
        
        for (int iter = 0; iter < iterations; iter++) {
            for (size_t i = 0; i < rows; i++) {
                for (size_t j = 0; j < cols; j++) {
                    sum += matrix[i][j];  // Go across rows
                }
            }
        }
        
        auto end = high_resolution_clock::now();
        auto duration = duration_cast<microseconds>(end - start).count();
        
        if (sum == 0) cout << "";
        return duration / 1000.0;
    }
    

    double measureColumnMajor(int iterations) {
        long long sum = 0;
        
        auto start = high_resolution_clock::now();
        
        for (int iter = 0; iter < iterations; iter++) {
            for (size_t j = 0; j < cols; j++) {
                for (size_t i = 0; i < rows; i++) {
                    sum += matrix[i][j];  // Go down columns
                }
            }
        }
        
        auto end = high_resolution_clock::now();
        auto duration = duration_cast<microseconds>(end - start).count();
        
        if (sum == 0) cout << "";
        return duration / 1000.0;
    }
    

    double measureDiagonal(int iterations) {
        long long sum = 0;
        
        auto start = high_resolution_clock::now();
        
        for (int iter = 0; iter < iterations; iter++) {
            for (size_t i = 0; i < rows && i < cols; i++) {
                sum += matrix[i][i];  // Access diagonal
            }
        }
        
        auto end = high_resolution_clock::now();
        auto duration = duration_cast<microseconds>(end - start).count();
        
        if (sum == 0) cout << "";
        return duration / 1000.0;
    }
    

    double measureBlocked(int blockSize, int iterations) {
        long long sum = 0;
        
        auto start = high_resolution_clock::now();
        
        for (int iter = 0; iter < iterations; iter++) {
            for (size_t ii = 0; ii < rows; ii += blockSize) {
                for (size_t jj = 0; jj < cols; jj += blockSize) {
                    // Process one block
                    for (size_t i = ii; i < min(ii + blockSize, rows); i++) {
                        for (size_t j = jj; j < min(jj + blockSize, cols); j++) {
                            sum += matrix[i][j];
                        }
                    }
                }
            }
        }
        
        auto end = high_resolution_clock::now();
        auto duration = duration_cast<microseconds>(end - start).count();
        
        if (sum == 0) cout << "";
        return duration / 1000.0;
    }
    
    size_t getTotalElements() const {
        return rows * cols;
    }
    
    double getSizeMB() const {
        return (rows * cols * sizeof(int)) / (1024.0 * 1024.0);
    }
};

void printMatrixHeader() {
    cout << "\n" << string(75, '=') << endl;
    cout << left << setw(20) << "Traversal Pattern" 
         << right << setw(15) << "Time (ms)" 
         << setw(20) << "vs Row-Major"
         << setw(20) << "Performance"
         << endl;
    cout << string(75, '-') << endl;
}

int main() {
    cout << "=== Advanced Cache Analysis: Matrix Operations ===\n" << endl;
    
    cout << "CONCEPT: Memory Layout in C++" << endl;
    cout << "In C++, 2D vectors are stored ROW-MAJOR:" << endl;
    cout << "  matrix[0][0], matrix[0][1], matrix[0][2], ..., matrix[1][0], matrix[1][1], ..." << endl;
    cout << "  [    Row 0 consecutive    ] [    Row 1 consecutive    ]" << endl;
    cout << "\nThis means:" << endl;
    cout << "  ✓ Row-wise access is SEQUENTIAL (cache-friendly)" << endl;
    cout << "  ✗ Column-wise access JUMPS between rows (cache-unfriendly)\n" << endl;
    
    // Test different matrix sizes
    vector<pair<size_t, size_t>> sizes = {
        {256, 256},    // 256 KB
        {512, 512},    // 1 MB
        {1024, 1024},  // 4 MB
        {2048, 2048}   // 16 MB
    };
    
    for (auto [rows, cols] : sizes) {
        MatrixCacheAnalyzer analyzer(rows, cols);
        
        cout << "\nMatrix Size: " << rows << " × " << cols 
             << " (" << fixed << setprecision(2) << analyzer.getSizeMB() << " MB)" << endl;
        
        int iterations = 10;
        
        double rowTime = analyzer.measureRowMajor(iterations);
        double colTime = analyzer.measureColumnMajor(iterations);
        double diagTime = analyzer.measureDiagonal(iterations);
        double blockedTime = analyzer.measureBlocked(64, iterations);
        
        printMatrixHeader();
        
        cout << left << setw(20) << "Row-Major (Good)" 
             << right << setw(15) << fixed << setprecision(3) << rowTime
             << setw(20) << "1.00x (baseline)"
             << setw(20) << "★★★★★"
             << endl;
             
        cout << left << setw(20) << "Column-Major (Bad)" 
             << right << setw(15) << fixed << setprecision(3) << colTime
             << setw(20) << fixed << setprecision(2) << (colTime/rowTime) << "x slower"
             << setw(20) << "★"
             << endl;
             
        cout << left << setw(20) << "Diagonal" 
             << right << setw(15) << fixed << setprecision(3) << diagTime
             << setw(20) << fixed << setprecision(2) << (diagTime/rowTime) << "x"
             << setw(20) << "★★★"
             << endl;
             
        cout << left << setw(20) << "Blocked (64×64)" 
             << right << setw(15) << fixed << setprecision(3) << blockedTime
             << setw(20) << fixed << setprecision(2) << (blockedTime/rowTime) << "x"
             << setw(20) << "★★★★"
             << endl;
        
        cout << string(75, '-') << endl;
    }
    
    cout << "\n=== KEY LESSONS ===" << endl;
    cout << "1. Row-major traversal is MUCH faster (sequential memory access)" << endl;
    cout << "2. Column-major can be 5-20x slower for large matrices!" << endl;
    cout << "3. This is why 'cache-aware' algorithms matter in real applications" << endl;
    cout << "4. Blocked/tiled algorithms maintain good cache locality for large data" << endl;
    cout << "\n=== REAL-WORLD IMPACT ===" << endl;
    cout << "• Image processing: Process row-by-row, not column-by-column" << endl;
    cout << "• Matrix multiplication: Use blocking (BLAS libraries do this)" << endl;
    cout << "• Game engines: Store data sequentially (ECS pattern)" << endl;
    cout << "• Databases: Columnar storage for analytics, row storage for transactions" << endl;
    
    return 0;
}
