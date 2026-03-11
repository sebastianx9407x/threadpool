#ifndef FUTURE_HPP
#define FUTURE_HPP

#include <condition_variable>
#include <functional>
#include <mutex>

class ThreadPool;

enum FutureStatus {
    NOT_STARTED = 0,
    IN_PROGRESS = 1,
    COMPLETE = 2,
};

struct Future {
    std::function<void *()> task;
    FutureStatus status{NOT_STARTED};
    void *result = nullptr;
    std::mutex statusMutex;
    std::condition_variable statusMutexCv;

    Future(std::function<void *()> task);

    void *get();
};

#endif // FUTURE_HPP
