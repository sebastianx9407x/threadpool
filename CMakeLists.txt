cmake_minimum_required(VERSION 3.10)
project(threadpool)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/threadpool.cpp
    src/worker.cpp
    src/future.cpp
)

# Create library
add_library(threadpool_lib ${SOURCES})

# Test executables
add_executable(test_fibonacci tests/test_fibonacci.cpp)
target_link_libraries(test_fibonacci threadpool_lib)

add_executable(test_nqueens tests/test_nqueens.cpp)
target_link_libraries(test_nqueens threadpool_lib)

add_executable(test_basic tests/test_basic.cpp)
target_link_libraries(test_basic threadpool_lib)

add_executable(test_concurrent tests/test_concurrent.cpp)
target_link_libraries(test_concurrent threadpool_lib)

add_executable(test_psum tests/test_psum.cpp)
target_link_libraries(test_psum threadpool_lib)

add_executable(test_mergesort tests/test_mergesort.cpp)
target_link_libraries(test_mergesort threadpool_lib)

add_executable(test_quicksort tests/test_quicksort.cpp)
target_link_libraries(test_quicksort threadpool_lib)
