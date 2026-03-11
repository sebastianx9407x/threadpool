/*
 * Basic ThreadPool Tests
 *
 * Test 1: Simple task execution - submit a single task and verify it runs.
 * Test 2: Multiple tasks - submit many tasks with an atomic counter to
 *         verify all tasks ran.
 *
 * Adapted from Fork-Join threadpool_test.c and threadpool_test2.c
 */
#include "threadpool.hpp"
#include "future.hpp"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <vector>

int main(int argc, char *argv[]) {
    int num_threads = 4;
    int num_tasks = 200;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-threads") == 0 && i + 1 < argc)
            num_threads = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "-tasks") == 0 && i + 1 < argc)
            num_tasks = std::atoi(argv[++i]);
    }

    // --- Test 1: Simple single task execution ---
    {
        ThreadPool pool(num_threads);

        auto start = std::chrono::high_resolution_clock::now();

        auto future = pool.submit([]() -> void* {
            // Simple addition: 20 + 22 = 42
            return (void *)(uintptr_t)(20 + 22);
        });

        void *raw = future->get();
        pool.shutdown();

        auto end = std::chrono::high_resolution_clock::now();
        auto duration =
            std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

        int result = (int)(uintptr_t)raw;
        if (result != 42) {
            std::cerr << "Test 1 FAILED: expected 42, got " << result << "\n";
            return 1;
        }

        std::cout << "test1_result = " << result << "\n";
        std::cout << "test1_time = " << duration.count() << "ms\n";
    }

    // --- Test 2: Multiple tasks with results ---
    {
        ThreadPool pool(num_threads);

        auto start = std::chrono::high_resolution_clock::now();

        std::vector<std::shared_ptr<Future>> futures;
        futures.reserve(num_tasks);

        for (int i = 0; i < num_tasks; ++i) {
            auto future = pool.submit([i]() -> void* {
                // Each task returns i * (i + 1)
                return (void *)(uintptr_t)(i * (i + 1));
            });
            futures.push_back(future);
        }

        bool all_correct = true;
        for (int i = 0; i < num_tasks; ++i) {
            int result = (int)(uintptr_t)futures[i]->get();
            if (result != i * (i + 1)) {
                std::cerr << "Test 2 FAILED: task " << i << " expected "
                          << i * (i + 1) << ", got " << result << "\n";
                all_correct = false;
            }
        }

        pool.shutdown();

        auto end = std::chrono::high_resolution_clock::now();
        auto duration =
            std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

        if (!all_correct) {
            return 1;
        }

        std::cout << "test2_tasks_completed = " << num_tasks << "\n";
        std::cout << "test2_all_correct = true\n";
        std::cout << "test2_time = " << duration.count() << "ms\n";
    }

    std::cout << "All basic tests passed.\n";
    return 0;
}
