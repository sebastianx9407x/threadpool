/*
 * Parallel Mergesort Test
 *
 * Fork-join recursive mergesort: above a threshold, submits the left half
 * as a subtask, sorts the right half directly, then merges after
 * future->get(). Below the threshold, uses serial mergesort.
 *
 * Adapted from Fork-Join mergesort.c
 *
 * CLI: -threads N -size M -seed S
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

static constexpr int SERIAL_THRESHOLD = 1000;
static constexpr int INSERTION_THRESHOLD = 16;

static void insertion_sort(std::vector<int> &arr, int lo, int hi) {
    for (int i = lo + 1; i <= hi; ++i) {
        int key = arr[i];
        int j = i - 1;
        while (j >= lo && arr[j] > key) {
            arr[j + 1] = arr[j];
            --j;
        }
        arr[j + 1] = key;
    }
}

static void merge(std::vector<int> &arr, std::vector<int> &tmp,
                  int left, int mid, int right) {
    if (arr[mid] <= arr[mid + 1])
        return;

    for (int i = left; i <= mid; ++i) {
        tmp[i] = arr[i];
    }

    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (tmp[i] <= arr[j])
            arr[k++] = tmp[i++];
        else
            arr[k++] = arr[j++];
    }

    while (i <= mid) {
        arr[k++] = tmp[i++];
    }
}

static void mergesort_serial(std::vector<int> &arr, std::vector<int> &tmp,
                             int left, int right) {
    if (right - left < INSERTION_THRESHOLD) {
        insertion_sort(arr, left, right);
        return;
    }
    int mid = left + (right - left) / 2;
    mergesort_serial(arr, tmp, left, mid);
    mergesort_serial(arr, tmp, mid + 1, right);
    merge(arr, tmp, left, mid, right);
}

static void *mergesort_parallel(ThreadPool &pool, std::vector<int> &arr,
                                std::vector<int> &tmp, int left, int right) {
    if (right - left <= SERIAL_THRESHOLD) {
        mergesort_serial(arr, tmp, left, right);
        return nullptr;
    }

    int mid = left + (right - left) / 2;

    // Submit left half as subtask
    auto future = pool.submit([&pool, &arr, &tmp, left, mid]() -> void* {
        return mergesort_parallel(pool, arr, tmp, left, mid);
    });

    // Sort right half directly
    mergesort_parallel(pool, arr, tmp, mid + 1, right);

    // Wait for left half
    future->get();

    merge(arr, tmp, left, mid, right);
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
    }

    std::mt19937 rng(seed);
    std::vector<int> arr(size);
    for (int i = 0; i < size; ++i) {
        arr[i] = rng();
    }

    std::vector<int> expected(arr);
    std::sort(expected.begin(), expected.end());

    std::vector<int> tmp(size);

    ThreadPool pool(num_threads);

    auto start = std::chrono::high_resolution_clock::now();

    auto root_future = pool.submit([&pool, &arr, &tmp, size]() -> void* {
        return mergesort_parallel(pool, arr, tmp, 0, size - 1);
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

    std::cout << "Mergesort test passed.\n";
    return 0;
}
