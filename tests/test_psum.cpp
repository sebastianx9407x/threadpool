/*
 * Parallel Sum Test
 *
 * Fork-join recursive divide-and-conquer: splits the array in half,
 * submits the right half as a subtask, computes the left half directly,
 * then collects via future->get(). Partial sums flow back as void*.
 *
 * Adapted from Fork-Join psum_test.c
 *
 * CLI: -threads N -size M
 */
#include "threadpool.hpp"
#include "future.hpp"
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <vector>

static constexpr int GRANULARITY = 100;

static void *parallel_sum(ThreadPool &pool, int *v, int beg, int end) {
    int len = end - beg;
    if (len < GRANULARITY) {
        uintptr_t sum = 0;
        for (int i = beg; i < end; i++)
            sum += v[i];
        return (void *)sum;
    }

    int mid = beg + len / 2;

    auto future = pool.submit([&pool, v, mid, end]() -> void* {
        return parallel_sum(pool, v, mid, end);
    });

    uintptr_t left_result = (uintptr_t)parallel_sum(pool, v, beg, mid);
    uintptr_t right_result = (uintptr_t)future->get();

    return (void *)(left_result + right_result);
}

int main(int argc, char *argv[]) {
    int num_threads = 4;
    int size = 1000000;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-threads") == 0 && i + 1 < argc)
            num_threads = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "-size") == 0 && i + 1 < argc)
            size = std::atoi(argv[++i]);
    }

    // Fill array with values: v[i] = i % 3
    std::vector<int> v(size);
    for (int i = 0; i < size; ++i) {
        v[i] = i % 3;
    }

    // Compute expected sum serially
    unsigned long long expected_sum = 0;
    for (int i = 0; i < size; ++i) {
        expected_sum += v[i];
    }

    ThreadPool pool(num_threads);

    auto start = std::chrono::high_resolution_clock::now();

    auto future = pool.submit([&pool, &v, size]() -> void* {
        return parallel_sum(pool, v.data(), 0, size);
    });

    unsigned long long result = (unsigned long long)(uintptr_t)future->get();

    pool.shutdown();

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start);

    std::cout << "size = " << size << "\n";
    std::cout << "expected_sum = " << expected_sum << "\n";
    std::cout << "parallel_sum = " << result << "\n";
    std::cout << "Total time: " << duration.count() << "ms\n";

    if (result != expected_sum) {
        std::cerr << "FAILED: expected " << expected_sum << ", got " << result
                  << "\n";
        return 1;
    }

    std::cout << "Parallel sum test passed.\n";
    return 0;
}
