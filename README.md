# Cache Performance Analysis in C++

A C++ project exploring how CPU cache behavior affects execution time under different memory access patterns.

## Overview

This project studies how memory access patterns influence performance in real programs. It includes benchmarks for array traversal, matrix access order, false sharing in multithreaded code, and an LRU-based cache simulation.

The goal was to observe practical effects of cache locality, memory layout, and cache line contention rather than treat these ideas only as theory.

## Files

- `cache_analysis.cpp`  
  Benchmarks sequential, random, and strided memory access for different array sizes.

- `matrix_cache_analysis.cpp`  
  Compares row-major and column-major traversal and includes blocked access for matrix-style workloads.

- `false_sharing.cpp`  
  Demonstrates performance impact when threads update variables that share the same cache line.

- `lru_cache_benchmark.cpp`  
  Simulates cache behavior in software using an LRU cache and compares hit rates across different access patterns.

- `Makefile`  
  Build commands for the project.

## Concepts Explored

- cache hierarchy
- spatial locality
- temporal locality
- cache lines
- memory access patterns
- matrix locality
- false sharing
- cache-aware optimization

## Build

Compile the programs using:

```bash
make  