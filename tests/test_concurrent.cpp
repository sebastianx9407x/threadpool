/*
 * Concurrency Test
 *
 * Verifies that tasks actually run concurrently when multiple worker
 * threads are available. Each task sleeps for a fixed duration and records
 * its start/end timestamps. After all tasks complete, we check that at
 * least (nthreads - 1) tasks were running concurrently at some point.
 *
 * Adapted from Fork-Join threadpool_test4.c
 */
#include "threadpool.hpp"
#include "future.hpp"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

struct TimeRange {
    int taskno;
    std::chrono::high_resolution_clock::time_point start;
    std::chrono::high_resolution_clock::time_point end;
};

int main(int argc, char *argv[]) {
    int num_threads = 4;
    int num_tasks = 40;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-threads") == 0 && i + 1 < argc)
            num_threads = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "-tasks") == 0 && i + 1 < argc)
            num_tasks = std::atoi(argv[++i]);
    }

    if (num_threads < 2) {
        std::cerr << "Cannot test for concurrency with only 1 thread\n";
        return 1;
    }

    std::vector<TimeRange> ranges(num_tasks);

    ThreadPool pool(num_threads);

    auto start = std::chrono::high_resolution_clock::now();

    std::cout << "starting " << num_tasks << " tasks...\n";

    std::vector<std::shared_ptr<Future>> futures;
    futures.reserve(num_tasks);

    for (int i = 0; i < num_tasks; ++i) {
        auto future = pool.submit([i, &ranges]() -> void* {
            ranges[i].taskno = i;
            ranges[i].start = std::chrono::high_resolution_clock::now();
            // Sleep 50ms to allow for overlap detection
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            ranges[i].end = std::chrono::high_resolution_clock::now();
            return nullptr;
        });
        futures.push_back(future);
    }

    for (auto &f : futures) {
        f->get();
    }

    pool.shutdown();

    auto end = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // Analyze concurrency: find the maximum number of tasks running
    // concurrently with any single task.
    int best = 0;
    for (int i = 0; i < num_tasks; ++i) {
        int conc_with_i = 0;
        for (int j = 0; j < num_tasks; ++j) {
            if (i == j) continue;
            // j was running when i started if j.start < i.start < j.end
            if (ranges[j].start < ranges[i].start &&
                ranges[i].start < ranges[j].end) {
                conc_with_i++;
            }
        }
        if (conc_with_i > best)
            best = conc_with_i;
    }

    std::cout << "max_concurrency = " << best + 1 << "\n";
    std::cout << "Total time: " << duration.count() << "ms\n";

    if (best < num_threads - 1) {
        std::cerr << "FAILED: expected at least " << num_threads
                  << " tasks running concurrently, but max parallelism was "
                  << best + 1 << "\n";
        return 1;
    }

    std::cout << "Concurrency test passed.\n";
    return 0;
}
