#pragma once

#include <string>

using namespace std;

class HTTPFetcher {
public:
    // Initialize libcurl environment globally (call once in main thread)
    static void global_init();
    
    // Cleanup libcurl environment globally
    static void global_cleanup();

    // Constructor configures the fetcher mode, latency, and total mock pages
    explicit HTTPFetcher(bool useMock = false, int simulatedLatencyMs = 0, int totalMockPages = 10000);
    ~HTTPFetcher();

    // Fetch HTML contents of a URL
    bool fetch(const string& url, string& htmlContent);

private:
    bool fetch_real(const string& url, string& htmlContent);
    bool fetch_mock(const string& url, string& htmlContent);

    bool m_useMock;
    int m_simulatedLatencyMs;
    int m_totalMockPages;
};
