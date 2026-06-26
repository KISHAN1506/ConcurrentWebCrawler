#include "ThreadPool.hpp"

using namespace std;

ThreadPool::ThreadPool(size_t numThreads) : m_stop(false) {
    m_workers.reserve(numThreads);
    for (size_t i = 0; i < numThreads; ++i) {
        m_workers.emplace_back(&ThreadPool::worker, this);
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

void ThreadPool::shutdown() {
    bool expected = false;
    // Ensure shutdown is only executed once
    if (m_stop.compare_exchange_strong(expected, true)) {
        m_queue.shutdown(); // Signal the queue to shut down
        for (auto& workerThread : m_workers) {
            if (workerThread.joinable()) {
                workerThread.join();
            }
        }
    }
}

void ThreadPool::worker() {
    function<void()> task;
    // Blocking pop: returns false when queue is shut down and empty
    while (m_queue.pop(task)) {
        task();
    }
}
