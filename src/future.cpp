#include "worker.hpp"
#include <cstddef>
#include <future.hpp>
#include <mutex>
#include <threadpool.hpp>

Future::Future(std::function<void *()> task)
    : task(std::move(task)) {}

void *Future::get() {
    std::unique_lock<std::mutex> statusMutexLock(statusMutex);
    if (status == NOT_STARTED) {
        status = IN_PROGRESS;
        statusMutexLock.unlock();
        result = task();
        statusMutexLock.lock();
        status = COMPLETE;
        statusMutexCv.notify_all();
    } else {
        statusMutexCv.wait(statusMutexLock, [this] { return status == COMPLETE; });
    }
    return result;
}
