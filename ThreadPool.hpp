#pragma once

#include <vector>
#include <thread>
#include <future>
#include <functional>
#include <memory>
#include <type_traits>
#include <atomic>
#include <stdexcept>
#include "ThreadSafeQueue.hpp"

using namespace std;

class ThreadPool {
public:
    // Initialize pool with specified number of worker threads (default 8)
    explicit ThreadPool(size_t numThreads = 8);
    
    // Destructor stops the pool and joins all threads
    ~ThreadPool();

    // Disable copy and assignment
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    // Submit a task to the pool, returning a future for the return value
    template <typename F, typename... Args>
    auto submit(F&& f, Args&&... args) -> future<std::invoke_result_t<F, Args...>> {
        using return_type = std::invoke_result_t<F, Args...>;

        // Use shared_ptr so the task can be copied into function
        auto task = make_shared<packaged_task<return_type()>>(
            bind(std::forward<F>(f), std::forward<Args>(args)...)
        );
        
        future<return_type> res = task->get_future();
        
        if (m_stop) {
            throw runtime_error("Submission failed: ThreadPool is shutting down or stopped");
        }
        
        m_queue.push([task]() { (*task)(); });
        return res;
    }

    // Gracefully shut down the pool (joins all workers)
    void shutdown();

private:
    // Internal loop executed by worker threads
    void worker();

    vector<thread> m_workers;
    ThreadSafeQueue<function<void()>> m_queue;
    atomic<bool> m_stop;
};
