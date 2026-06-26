#pragma once

#include <string>
#include <unordered_set>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <queue>
#include "HTTPFetcher.hpp"
#include "ThreadPool.hpp"

using namespace std;

class WebCrawler {
public:
    // Initialize the crawler with fetcher settings
    explicit WebCrawler(bool useMock = false, int simulatedLatencyMs = 0, int totalMockPages = 10000);
    ~WebCrawler();

    // Run sequential crawl starting from seedUrl up to maxPages
    size_t crawl_sequential(const string& seedUrl, size_t maxPages);

    // Run concurrent crawl starting from seedUrl up to maxPages using ThreadPool
    size_t crawl_concurrent(const string& seedUrl, size_t maxPages, size_t numThreads = 8);

    // Get a copy of the visited URLs
    unordered_set<string> get_visited_urls() const;

private:
    // Thread task executing fetch and parse for a single URL
    void crawl_task(const string& url, size_t maxPages, ThreadPool& pool);

    // Thread-safe check and insertion to visited set (returns true if newly marked visited)
    bool mark_visited(const string& url, size_t maxPages);

    HTTPFetcher m_fetcher;
    
    // Visited URLs tracking
    mutable mutex m_visitedMutex;
    unordered_set<string> m_visited;
    
    // Synchronization for concurrent crawling completion
    atomic<int> m_activeTasks{0};
    mutex m_doneMutex;
    condition_variable m_doneCond;
};
