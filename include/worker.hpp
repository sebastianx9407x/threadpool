#ifndef WORKER_HPP
#define WORKER_HPP

#include <deque>
#include <memory>
#include <mutex>
#include <random>
#include <stop_token>
#include <thread>

class Future;
class ThreadPool;

class Worker {
  public:
    Worker(ThreadPool *threadpool, int workerId);
    ~Worker() = default;

  private:
    ThreadPool *threadpool;
    const int workerId;
    const int maxRetries;
    std::mt19937 rng;
    std::uniform_int_distribution<int> dist;
    std::jthread workerThread;

    std::deque<std::shared_ptr<Future>> localTasksQueue;
    std::mutex localTaskQueueMutex;

    void start();
    void run(std::stop_token stopToken);
    std::shared_ptr<Future> getTask();
    void executeTask(std::shared_ptr<Future> future);

    friend class ThreadPool;
    friend class Future;
};

extern thread_local Worker *currentWorker;

#endif // WORKER_HPP
