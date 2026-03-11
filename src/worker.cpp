#include <cstddef>
#include <functional>
#include <future.hpp>
#include <memory>
#include <mutex>
#include <random>
#include <stop_token>
#include <thread>
#include <threadpool.hpp>
#include <utility>
#include <worker.hpp>

thread_local Worker *currentWorker = nullptr;

Worker::Worker(ThreadPool *threadpool, int workerId)
    : threadpool(threadpool), workerId(workerId),
      maxRetries(threadpool->totalThreads / 2), rng(workerId),
      dist(0, threadpool->totalThreads - 1) {}

void Worker::start() {
    workerThread =
        std::jthread([this](std::stop_token stopToken) { run(stopToken); });
}

void Worker::run(std::stop_token stopToken) {
    currentWorker = this;
    while (!stopToken.stop_requested() || !localTasksQueue.empty() ||
           !threadpool->globalQueue.empty()) {
        std::shared_ptr<Future> curFuture = getTask();

        if (curFuture != nullptr) {
            executeTask(curFuture);
        } else {
            std::unique_lock<std::mutex> globalQueueLock(
                threadpool->globalQueueMutex);
            threadpool->globalQueueCv.wait(globalQueueLock, stopToken, [this] {
                return !threadpool->globalQueue.empty();
            });
        }
    }
}

std::shared_ptr<Future> Worker::getTask() {
    std::shared_ptr<Future> curFuture = nullptr;
    {
        std::lock_guard<std::mutex> localQueueLock(localTaskQueueMutex);
        if (!localTasksQueue.empty()) {
            curFuture = std::move(localTasksQueue.front());
            localTasksQueue.pop_front();
        }
    }
    if (curFuture == nullptr) {
        std::lock_guard<std::mutex> globalQueueLock(
            threadpool->globalQueueMutex);
        if (!threadpool->globalQueue.empty()) {
            curFuture = std::move(threadpool->globalQueue.front());
            threadpool->globalQueue.pop();
        }
    }
    if (curFuture == nullptr && threadpool->totalThreads > 1) {
        int target = workerId;
        int retries = 0;
        while (target == workerId && retries < maxRetries) {
            retries++;
            target = dist(rng);
        }

        Worker *randomWorker = threadpool->workers[target].get();
        {
            std::lock_guard<std::mutex> randomWorkerQueueLock(
                randomWorker->localTaskQueueMutex);
            if (!randomWorker->localTasksQueue.empty()) {
                curFuture = std::move(randomWorker->localTasksQueue.back());
                randomWorker->localTasksQueue.pop_back();
            }
        }
    }
    return curFuture;
}

void Worker::executeTask(std::shared_ptr<Future> future) {
    {
        std::lock_guard<std::mutex> statusMutexLock(future->statusMutex);
        if (future->status != NOT_STARTED)
            return;
        future->status = IN_PROGRESS;
    }
    future->result = future->task();
    {
        std::lock_guard<std::mutex> statusMutexLock(future->statusMutex);
        future->status = COMPLETE;
    }
    future->statusMutexCv.notify_all();
}