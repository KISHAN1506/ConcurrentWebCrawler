#include "HTTPFetcher.hpp"
#include <curl/curl.h>
#include <chrono>
#include <thread>
#include <stdexcept>

using namespace std;

void HTTPFetcher::global_init() {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

void HTTPFetcher::global_cleanup() {
    curl_global_cleanup();
}

HTTPFetcher::HTTPFetcher(bool useMock, int simulatedLatencyMs, int totalMockPages)
    : m_useMock(useMock),
      m_simulatedLatencyMs(simulatedLatencyMs),
      m_totalMockPages(totalMockPages) {}

HTTPFetcher::~HTTPFetcher() {}

static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t totalSize = size * nmemb;
    string* str = static_cast<string*>(userp);
    str->append(static_cast<char*>(contents), totalSize);
    return totalSize;
}

bool HTTPFetcher::fetch(const string& url, string& htmlContent) {
    if (m_useMock && url.rfind("http://mock.local/", 0) == 0) {
        return fetch_mock(url, htmlContent);
    }
    return fetch_real(url, htmlContent);
}

bool HTTPFetcher::fetch_real(const string& url, string& htmlContent) {
    CURL* curl = curl_easy_init();
    if (!curl) return false;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &htmlContent);
    
    // Follow HTTP redirects
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    
    // Set response timeout (10 seconds)
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    
    // Standard User-Agent to prevent basic request blocking
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "ConcurrentWebCrawler/1.0");

    // Disable SSL verification for development friendliness
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    return (res == CURLE_OK);
}

bool HTTPFetcher::fetch_mock(const string& url, string& htmlContent) {
    string prefix = "http://mock.local/page_";
    if (url.rfind(prefix, 0) != 0) {
        return false;
    }
    
    string numStr = url.substr(prefix.length());
    int pageNum = 0;
    try {
        pageNum = stoi(numStr);
    } catch (...) {
        return false;
    }

    if (pageNum < 0 || pageNum >= m_totalMockPages) {
        return false;
    }

    // Simulate network delay/latency
    if (m_simulatedLatencyMs > 0) {
        this_thread::sleep_for(chrono::milliseconds(m_simulatedLatencyMs));
    }

    // Generate links that create a connected graph covering all pages
    int next1 = (pageNum * 2 + 1) % m_totalMockPages;
    int next2 = (pageNum * 2 + 2) % m_totalMockPages;
    int next3 = (pageNum + 1) % m_totalMockPages;

    htmlContent = "<html><head><title>Mock Page " + to_string(pageNum) + "</title></head><body>";
    htmlContent += "<h1>Mock Page Contents for page " + to_string(pageNum) + "</h1>";
    htmlContent += "<p>Links:</p>";
    htmlContent += "<ul>";
    htmlContent += "<li><a href=\"http://mock.local/page_" + to_string(next1) + "\">Next 1</a></li>";
    htmlContent += "<li><a href=\"http://mock.local/page_" + to_string(next2) + "\">Next 2</a></li>";
    htmlContent += "<li><a href=\"http://mock.local/page_" + to_string(next3) + "\">Next 3</a></li>";
    htmlContent += "</ul>";
    htmlContent += "</body></html>";

    return true;
}
