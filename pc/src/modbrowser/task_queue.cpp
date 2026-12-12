#include "cr/modbrowser/task_queue.hpp"

namespace cr::modbrowser {
    void TaskQueue::push(std::function<void()> task) {
        std::lock_guard lock(mutex_);
        if (stopping_)
            return;
        tasks_.push_back(std::move(task));
        if (!thread_.joinable())
            thread_ = std::thread(&TaskQueue::run, this);
        wake_.notify_one();
    }

    void TaskQueue::stop() {
        {
            std::lock_guard lock(mutex_);
            stopping_ = true;
        }
        wake_.notify_all();
        if (thread_.joinable())
            thread_.join();
    }

    void TaskQueue::run() {
        for (;;) {
            std::function<void()> task;
            {
                std::unique_lock lock(mutex_);
                wake_.wait(lock, [this] { return stopping_ || !tasks_.empty(); });
                if (stopping_)
                    return;
                task = std::move(tasks_.front());
                tasks_.pop_front();
            }
            task();
        }
    }
}
