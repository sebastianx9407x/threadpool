/*
 * Parallel N-Queens Test
 *
 * Fork-join recursive solver: above a parallel depth threshold, each
 * column placement is submitted as a subtask. Below the threshold,
 * recurse serially. Solution counts flow back through future->get().
 *
 * Adapted from Fork-Join nqueens.c
 *
 * CLI: -n N -threads T -depth D
 */
#include "threadpool.hpp"
#include "future.hpp"
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <vector>

static int valid_solutions[] = {0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680,
                                14200, 73712, 365596, 2279184, 14772512,
                                95815104, 666090624};

static int max_parallel_depth = 6;

static bool is_safe(const std::vector<int> &board, int row, int col) {
    for (int i = 0; i < row; ++i) {
        if (board[i] == col || board[i] - i == col - row ||
            board[i] + i == col + row) {
            return false;
        }
    }
    return true;
}

static long backtrack_serial(std::vector<int> &board, int N, int row) {
    if (row == N)
        return 1;

    long solutions = 0;
    for (int col = 0; col < N; ++col) {
        if (is_safe(board, row, col)) {
            board[row] = col;
            solutions += backtrack_serial(board, N, row + 1);
            board[row] = -1;
        }
    }
    return solutions;
}

static void *backtrack_parallel(ThreadPool &pool, std::vector<int> board,
                                int N, int row) {
    if (row == N)
        return (void *)(uintptr_t)1;

    if (row >= max_parallel_depth) {
        long solutions = backtrack_serial(board, N, row);
        return (void *)(uintptr_t)solutions;
    }

    // Submit each column placement as a subtask (except the last one)
    std::vector<std::shared_ptr<Future>> futures;
    long solutions = 0;

    for (int col = 0; col < N; ++col) {
        if (!is_safe(board, row, col))
            continue;

        board[row] = col;

        if (col < N - 1) {
            // Capture board by value for the subtask
            auto board_copy = board;
            futures.push_back(pool.submit([&pool, board_copy, N, row]() -> void* {
                return backtrack_parallel(pool, board_copy, N, row + 1);
            }));
        } else {
            // Execute the last one directly
            solutions += (uintptr_t)backtrack_parallel(pool, board, N, row + 1);
        }

        board[row] = -1;
    }

    for (auto &f : futures) {
        solutions += (uintptr_t)f->get();
    }

    return (void *)(uintptr_t)solutions;
}

int main(int argc, char *argv[]) {
    int num_threads = 4;
    int n = 8;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-n") == 0 && i + 1 < argc)
            n = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "-threads") == 0 && i + 1 < argc)
            num_threads = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "-depth") == 0 && i + 1 < argc)
            max_parallel_depth = std::atoi(argv[++i]);
    }

    if (n < 0 || n > 18) {
        std::cerr << "N must be between 0 and 18\n";
        return 1;
    }

    ThreadPool pool(num_threads);

    auto start = std::chrono::high_resolution_clock::now();

    std::vector<int> board(n, -1);
    auto future = pool.submit([&pool, board, n]() -> void* {
        return backtrack_parallel(pool, board, n, 0);
    });

    long solutions = (long)(uintptr_t)future->get();

    pool.shutdown();

    auto end = std::chrono::high_resolution_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "solutions(" << n << "-Queens) = " << solutions << "\n";
    std::cout << "Total time: " << duration.count() << "ms\n";

    if (solutions != valid_solutions[n]) {
        std::cerr << "FAILED: expected " << valid_solutions[n] << ", got "
                  << solutions << "\n";
        return 1;
    }

    std::cout << "N-Queens test passed.\n";
    return 0;
}
