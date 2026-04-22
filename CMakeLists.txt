cmake_minimum_required(VERSION 4.2)
project(OrderBook)

set(CMAKE_CXX_STANDARD 20)

add_executable(OrderBook main.cpp
        OrderBook.cpp
        OrderBook.h)
