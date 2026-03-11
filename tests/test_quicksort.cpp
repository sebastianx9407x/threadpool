/*
 * Parallel Quicksort Test
 *
 * Fork-join recursive quicksort: above a depth threshold, submits the
 * left partition as a subtask, sorts the right partition directly, then
 * waits via future->get(). Below the threshold, uses serial quicksort.
 *
 * Adapted from Fork-Join quicksort.c
 *
 * CLI: -threads N -size M -seed S -depth D
 */
#include "threadpool.hpp"
#include "future.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <random>
#include <vector>

static int max_parallel_depth = 4;

static int partition(std::vector<int> &arr, int left, int right) {
    int mid = left + (right - left) / 2;
    std::swap(arr[left], arr[mid]);

    int pivot = arr[left];
    int last = left;

    for (int i = left + 1; i <= right; ++i) {
        if (arr[i] < pivot) {
            ++last;
            std::swap(arr[last], arr[i]);
        }
    }

    std::swap(arr[left], arr[last]);
    return last;
}

static void quicksort_serial(std::vector<int> &arr, int left, int right) {
    if (left >= right)
        return;

    int split = partition(arr, left, right);
    quicksort_serial(arr, left, split - 1);
    quicksort_serial(arr, split + 1, right);
}

static void *quicksort_parallel(ThreadPool &pool, std::vector<int> &arr,
                                 int left, int right, int depth) {
    if (left >= right)
        return nullptr;

    int split = partition(arr, left, right);

    if (depth < 1) {
        quicksort_serial(arr, left, split - 1);
        quicksort_serial(arr, split + 1, right);
    } else {
        // Submit left partition as subtask
        auto future = pool.submit([&pool, &arr, left, split_minus = split - 1, depth]() -> void* {
            return quicksort_parallel(pool, arr, left, split_minus, depth - 1);
        });

        // Sort right partition directly
        quicksort_parallel(pool, arr, split + 1, right, depth - 1);

        // Wait for left partition
        future->get();
    }

    return nullptr;
}

static bool check_sorted(const std::vector<int> &arr) {
    for (size_t i = 1; i < arr.size(); ++i) {
        if (arr[i - 1] > arr[i])
            return false;
    }
    return true;
}

int main(int argc, char *argv[]) {
    int num_threads = 4;
    int size = 100000;
    int seed = 42;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-threads") == 0 && i + 1 < argc)
            num_threads = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "-size") == 0 && i + 1 < argc)
            size = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "-seed") == 0 && i + 1 < argc)
            seed = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "-depth") == 0 && i + 1 < argc)
            max_parallel_depth = std::atoi(argv[++i]);
    }

    std::mt19937 rng(seed);
    std::vector<int> arr(size);
    for (int i = 0; i < size; ++i) {
        arr[i] = rng();
    }

    std::vector<int> expected(arr);
    std::sort(expected.begin(), expected.end());

    ThreadPool pool(num_threads);

    auto start = std::chrono::high_resolution_clock::now();

    auto root_future = pool.submit([&pool, &arr, size]() -> void* {
        return quicksort_parallel(pool, arr, 0, size - 1, max_parallel_depth);
    });

    root_future->get();
    pool.shutdown();

    auto end = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    bool sorted = check_sorted(arr);
    bool matches = (arr == expected);

    std::cout << "size = " << size << "\n";
    std::cout << "sorted = " << (sorted ? "true" : "false") << "\n";
    std::cout << "matches_expected = " << (matches ? "true" : "false") << "\n";
    std::cout << "Total time: " << duration.count() << "ms\n";

    if (!sorted || !matches) {
        std::cerr << "FAILED: array is not correctly sorted\n";
        return 1;
    }

    std::cout << "Quicksort test passed.\n";
    return 0;
}
