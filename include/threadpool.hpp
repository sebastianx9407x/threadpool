#ifndef THREADPOOL_HPP
#define THREADPOOL_HPP

#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <queue>
#include <vector>

class Worker;
class Future;

class ThreadPool {
  public:
    explicit ThreadPool(size_t num_threads);
    ~ThreadPool();

    std::shared_ptr<Future> submit(std::function<void*()> task);
    void shutdown();

  private:
    size_t totalThreads;
    std::vector<std::unique_ptr<Worker>> workers;
    std::queue<std::shared_ptr<Future>> globalQueue;
    std::mutex globalQueueMutex;
    std::condition_variable_any globalQueueCv;
    std::atomic<bool> shutdownFlag;

    friend class Worker;
};

#endif // THREADPOOL_HPP
