#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <utility>

using namespace std;

template <typename T>
class ThreadSafeQueue {
public:
    ThreadSafeQueue() : m_shutdown(false) {}

    ~ThreadSafeQueue() {
        shutdown();
    }

    // Disable copy and assignment
    ThreadSafeQueue(const ThreadSafeQueue&) = delete;
    ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;

    // Push an item into the queue
    void push(T value) {
        {
            lock_guard<mutex> lock(m_mutex);
            if (m_shutdown) {
                return; // Do not accept new items after shutdown
            }
            m_queue.push(std::move(value));
        }
        m_cond.notify_one();
    }

    // Pop an item from the queue, blocking if empty until notified or shut down
    // Returns true if an item was popped, false if queue is shut down and empty
    bool pop(T& value) {
        unique_lock<mutex> lock(m_mutex);
        m_cond.wait(lock, [this]() {
            return !m_queue.empty() || m_shutdown;
        });

        if (m_queue.empty() && m_shutdown) {
            return false;
        }

        value = std::move(m_queue.front());
        m_queue.pop();
        return true;
    }

    // Non-blocking pop, returns immediately with true if popped, false if empty
    bool try_pop(T& value) {
        lock_guard<mutex> lock(m_mutex);
        if (m_queue.empty()) {
            return false;
        }
        value = std::move(m_queue.front());
        m_queue.pop();
        return true;
    }

    // Signals shutdown to all waiting threads and prevents further queueing
    void shutdown() {
        {
            lock_guard<mutex> lock(m_mutex);
            m_shutdown = true;
        }
        m_cond.notify_all();
    }

    // Check if the queue is empty
    bool empty() const {
        lock_guard<mutex> lock(m_mutex);
        return m_queue.empty();
    }

    // Get current size of the queue
    size_t size() const {
        lock_guard<mutex> lock(m_mutex);
        return m_queue.size();
    }

    // Check if the queue has been shut down
    bool is_shutdown() const {
        lock_guard<mutex> lock(m_mutex);
        return m_shutdown;
    }

private:
    mutable mutex m_mutex;
    queue<T> m_queue;
    condition_variable m_cond;
    bool m_shutdown;
};
