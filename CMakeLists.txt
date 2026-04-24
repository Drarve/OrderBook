cmake_minimum_required(VERSION 3.20)
project(OrderBook)

set(CMAKE_CXX_STANDARD 20)

# Include directories
include_directories(include)

# Add executable
add_executable(OrderBook
        src/main.cpp
        src/OrderBook.cpp
        src/OrderBookMap.cpp
        include/OrderPool.h
)

# Benchmark executable — always compiled with -O2
add_executable(Benchmark
        src/benchmark.cpp
        src/OrderBook.cpp
        src/OrderBookMap.cpp
        include/OrderPool.h
)
target_compile_options(Benchmark PRIVATE -O2)
