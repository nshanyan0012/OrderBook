cmake_minimum_required(VERSION 3.16)
project(OrderBook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

add_library(orderbook src/OrderBook.cpp)
target_include_directories(orderbook PUBLIC include)

add_executable(orderbook_cli src/main.cpp)
target_link_libraries(orderbook_cli PRIVATE orderbook)

enable_testing()
add_executable(orderbook_tests tests/test_orderbook.cpp)
target_link_libraries(orderbook_tests PRIVATE orderbook)
target_compile_options(orderbook_tests PRIVATE -UNDEBUG)
add_test(NAME orderbook_tests COMMAND orderbook_tests)
