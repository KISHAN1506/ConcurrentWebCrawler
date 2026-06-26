#include "WebCrawler.hpp"
#include "HTMLParser.hpp"
#include <iostream>

using namespace std;

WebCrawler::WebCrawler(bool useMock, int simulatedLatencyMs, int totalMockPages)
    : m_fetcher(useMock, simulatedLatencyMs, totalMockPages),
      m_activeTasks(0) {}

WebCrawler::~WebCrawler() {}

bool WebCrawler::mark_visited(const string& url, size_t maxPages) {
    lock_guard<mutex> lock(m_visitedMutex);
    
    // Check if limit has been reached
    if (m_visited.size() >= maxPages) {
        return false;
    }
    
    // Attempt to insert
    auto [iter, inserted] = m_visited.insert(url);
    return inserted;
}

unordered_set<string> WebCrawler::get_visited_urls() const {
    lock_guard<mutex> lock(m_visitedMutex);
    return m_visited;
}

size_t WebCrawler::crawl_sequential(const string& seedUrl, size_t maxPages) {
    {
        lock_guard<mutex> lock(m_visitedMutex);
        m_visited.clear();
    }

    queue<string> queue;
    if (mark_visited(seedUrl, maxPages)) {
        queue.push(seedUrl);
    }

    while (!queue.empty()) {
        string url = queue.front();
        queue.pop();

        string html;
        if (m_fetcher.fetch(url, html)) {
            vector<string> links = HTMLParser::extract_links(url, html);
            for (const auto& link : links) {
                // In mock mode, only crawl mock URLs to avoid hitting the internet
                if (url.rfind("http://mock.local/", 0) == 0 && link.rfind("http://mock.local/", 0) != 0) {
                    continue;
                }
                
                if (mark_visited(link, maxPages)) {
                    queue.push(link);
                }
            }
        }
    }

    lock_guard<mutex> lock(m_visitedMutex);
    return m_visited.size();
}

size_t WebCrawler::crawl_concurrent(const string& seedUrl, size_t maxPages, size_t numThreads) {
    {
        lock_guard<mutex> lock(m_visitedMutex);
        m_visited.clear();
    }
    m_activeTasks = 0;

    ThreadPool pool(numThreads);

    if (mark_visited(seedUrl, maxPages)) {
        m_activeTasks++;
        pool.submit([this, seedUrl, maxPages, &pool]() {
            crawl_task(seedUrl, maxPages, pool);
        });
    }

    // Wait for all crawl tasks to complete
    unique_lock<mutex> lock(m_doneMutex);
    m_doneCond.wait(lock, [this]() {
        return m_activeTasks == 0;
    });

    pool.shutdown();

    lock_guard<mutex> lockVisited(m_visitedMutex);
    return m_visited.size();
}

void WebCrawler::crawl_task(const string& url, size_t maxPages, ThreadPool& pool) {
    string html;
    if (m_fetcher.fetch(url, html)) {
        vector<string> links = HTMLParser::extract_links(url, html);
        for (const auto& link : links) {
            // Keep local to mock if the base URL was mock
            if (url.rfind("http://mock.local/", 0) == 0 && link.rfind("http://mock.local/", 0) != 0) {
                continue;
            }

            if (mark_visited(link, maxPages)) {
                m_activeTasks++;
                try {
                    pool.submit([this, link, maxPages, &pool]() {
                        crawl_task(link, maxPages, pool);
                    });
                } catch (...) {
                    // Decrement active tasks count if submission failed (e.g. pool shutting down)
                    if (--m_activeTasks == 0) {
                        lock_guard<mutex> lock(m_doneMutex);
                        m_doneCond.notify_all();
                    }
                }
            }
        }
    }

    // Task finished: decrement active task count
    if (--m_activeTasks == 0) {
        lock_guard<mutex> lock(m_doneMutex);
        m_doneCond.notify_all();
    }
}
