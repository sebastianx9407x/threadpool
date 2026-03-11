#include <cstddef>
#include <memory>
#include <mutex>
#include <threadpool.hpp>
#include <future.hpp>
#include <utility>
#include <worker.hpp>

ThreadPool::ThreadPool(size_t numThreads)
    : totalThreads(numThreads), shutdownFlag(false) {
    for (size_t i = 0; i < totalThreads; ++i) {
        workers.emplace_back(std::make_unique<Worker>(this, i));
    }

    for (auto &worker : workers) {
        worker->start();
    }
}

ThreadPool::~ThreadPool() { shutdown(); }

std::shared_ptr<Future> ThreadPool::submit(std::function<void*()> task) {
    bool globalQueueUsed = false;
    std::shared_ptr<Future> future = std::make_shared<Future>(std::move(task));      
    if (currentWorker == nullptr) {
        std::lock_guard<std::mutex> globalQueueLock(globalQueueMutex);
        globalQueue.emplace(future);
        globalQueueUsed = true;
    }
    else {
        std::lock_guard<std::mutex> localWorkerQueueLock(currentWorker->localTaskQueueMutex);
        currentWorker->localTasksQueue.emplace_front(future);           
    }
    if (globalQueueUsed) {
        globalQueueCv.notify_one();
    }
    return future;
}

void ThreadPool::shutdown() {
    if (shutdownFlag)
        return;
    shutdownFlag = true;

    for (auto &worker : workers) {
        worker->workerThread.request_stop();
    }

    globalQueueCv.notify_all();

    for (auto &worker : workers) {
        worker->workerThread.join();
    }
}
