cmake_minimum_required(VERSION 3.16)
project(order_matching_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(engine_tests 
  tests/order_test.cpp
  tests/order_book_test.cpp 
  tests/matching_test.cpp 
  tests/cancel_test.cpp
  tests/command_test.cpp
)
target_include_directories(engine_tests PRIVATE include)
target_link_libraries(engine_tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(engine_tests)

add_executable(engine src/main.cpp)
target_include_directories(engine PRIVATE include)
