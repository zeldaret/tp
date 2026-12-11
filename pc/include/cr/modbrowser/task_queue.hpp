#ifndef CR_MODBROWSER_TASK_QUEUE_HPP
#define CR_MODBROWSER_TASK_QUEUE_HPP

#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>

namespace cr::modbrowser {
    class TaskQueue {
    public:
        void push(std::function<void()> task);

        void stop();

    private:
        void run();

        std::mutex mutex_;
        std::condition_variable wake_;
        std::deque<std::function<void()>> tasks_;
        std::thread thread_;
        bool stopping_ = false;
    };
}

#endif
