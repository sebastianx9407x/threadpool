# Fork-Join ThreadPool with Work Stealing

A C++20 work-stealing thread pool with fork-join support, built from scratch as a learning project.

## Features

- **Fork-Join Parallelism**: Tasks can submit subtasks and wait on their results via `Future::get()`, enabling recursive parallel algorithms
- **Work Stealing**: Idle workers steal tasks from random peers to balance load dynamically
- **Two-Level Queuing**: Global queue for external submissions, per-worker local deques for internal task flow
- **LIFO Local / FIFO Steal**: Workers process their own tasks depth-first (LIFO) for cache locality; thieves take from the opposite end (FIFO) for larger work units
- **Futures**: `submit()` returns a `shared_ptr<Future>` with a `get()` that blocks until the result is ready

## Architecture

```
                  submit()
                     |
                     v
              +-------------+
              | Global Queue |  (std::queue<shared_ptr<Future>>)
              +-------------+
               /     |     \
              v      v      v
         +-------+ +-------+ +-------+
         |Worker 0| |Worker 1| |Worker 2|  (std::deque per worker)
         +-------+ +-------+ +-------+
              \      |      /
               steal randomly
```

1. `submit()` pushes to the global queue (external caller) or the current worker's local deque (internal)
2. Workers pull from: local deque -> global queue -> random peer's deque
3. `Future::get()` executes the task inline if not yet started, otherwise waits on a condition variable

## Building

```bash
mkdir -p build && cd build
cmake ..
make
```

## Running Tests

```bash
python3 tests/run_tests.py        # run all tests
python3 tests/run_tests.py -t fib  # filter by name
python3 tests/run_tests.py -v      # verbose output
```

### Test Suite

| Test | Description |
|------|-------------|
| `test_basic` | Single task execution and multi-task correctness |
| `test_concurrent` | Verifies tasks run in parallel via timestamp overlap |
| `test_fibonacci` | Recursive parallel fibonacci (fork-join) |
| `test_nqueens` | Parallel N-Queens backtracking solver |
| `test_psum` | Recursive parallel sum (divide-and-conquer) |
| `test_mergesort` | Parallel mergesort with serial cutoff |
| `test_quicksort` | Parallel quicksort with depth-limited parallelism |

## Project Structure

```
threadpool/
├── include/
│   ├── threadpool.hpp   # ThreadPool: global queue, submit(), shutdown()
│   ├── worker.hpp       # Worker: local deque, run loop, work stealing
│   └── future.hpp       # Future: task wrapper, status tracking, get()
├── src/
│   ├── threadpool.cpp
│   ├── worker.cpp
│   └── future.cpp
├── tests/
│   ├── run_tests.py     # Test runner with build, validation, timing
│   ├── test_basic.cpp
│   ├── test_concurrent.cpp
│   ├── test_fibonacci.cpp
│   ├── test_nqueens.cpp
│   ├── test_psum.cpp
│   ├── test_mergesort.cpp
│   └── test_quicksort.cpp
└── CMakeLists.txt
```
