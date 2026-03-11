/*
 * Parallel Fibonacci Test
 *
 * Fork-join recursive fibonacci: fib(n) submits fib(n-2) as a subtask,
 * computes fib(n-1) directly, then collects the result via future->get().
 *
 * Adapted from Fork-Join fib_test.c
 *
 * CLI: -val N -threads T
 */
#include "threadpool.hpp"
#include "future.hpp"
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>

static void *fibonacci(ThreadPool &pool, unsigned n) {
    if (n <= 1)
        return (void *)(uintptr_t)n;

    auto future = pool.submit([&pool, n]() -> void* {
        return fibonacci(pool, n - 2);
    });

    uintptr_t left = (uintptr_t)fibonacci(pool, n - 1);
    uintptr_t right = (uintptr_t)future->get();

    return (void *)(left + right);
}

int main(int argc, char *argv[]) {
    int num_threads = 4;
    int fib_n = 30;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-val") == 0 && i + 1 < argc)
            fib_n = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "-threads") == 0 && i + 1 < argc)
            num_threads = std::atoi(argv[++i]);
    }

    // Compute expected result serially
    unsigned long long F[fib_n + 1];
    F[0] = 0;
    F[1] = 1;
    for (int i = 2; i <= fib_n; i++) {
        F[i] = F[i - 1] + F[i - 2];
    }

    ThreadPool pool(num_threads);

    auto start = std::chrono::high_resolution_clock::now();

    auto future = pool.submit([&pool, fib_n]() -> void* {
        return fibonacci(pool, fib_n);
    });

    unsigned long long result = (unsigned long long)(uintptr_t)future->get();

    pool.shutdown();

    auto end = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "fib(" << fib_n << ") = " << result << "\n";
    std::cout << "Total time: " << duration.count() << "ms\n";

    if (result != F[fib_n]) {
        std::cerr << "FAILED: expected " << F[fib_n] << ", got " << result
                  << "\n";
        return 1;
    }

    std::cout << "Fibonacci test passed.\n";
    return 0;
}
