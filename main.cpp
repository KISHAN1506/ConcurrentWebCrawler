#include <iostream>
#include <string>
#include <chrono>
#include <iomanip>
#include <unordered_set>
#include "WebCrawler.hpp"

using namespace std;

void print_usage() {
    cout << "Usage: ./crawler [options]\n\n"
         << "Options:\n"
         << "  --benchmark             Run the sequential vs concurrent benchmark\n"
         << "  --url <URL>             Crawl a real live web page\n"
         << "  --max-pages <N>         Maximum pages to crawl (default: 50 for live, 10000 for benchmark)\n"
         << "  --threads <T>           Number of worker threads (default: 8)\n"
         << "  --latency <ms>          Simulated latency per mock page in ms (default: 1)\n"
         << "  --urls <N>              Total mock URLs generated for benchmark (default: 10000)\n"
         << "  --help                  Show this help message\n";
}

void run_benchmark(int totalUrls, int latencyMs, int threadCount) {
    cout << "========================================================\n";
    cout << "         CONCURRENT WEB CRAWLER BENCHMARK RUNNER        \n";
    cout << "========================================================\n";
    cout << "Parameters:\n";
    cout << "  - Mock URLs to Crawl:   " << totalUrls << "\n";
    cout << "  - Simulated Latency:    " << latencyMs << " ms / request\n";
    cout << "  - Worker Threads:       " << threadCount << "\n\n";

    cout << "[1/2] Running Sequential Crawl..." << flush;
    auto seqStart = chrono::high_resolution_clock::now();
    WebCrawler seqCrawler(true, latencyMs, totalUrls);
    size_t seqVisited = seqCrawler.crawl_sequential("http://mock.local/page_0", totalUrls);
    auto seqEnd = chrono::high_resolution_clock::now();
    double seqDuration = chrono::duration<double, milli>(seqEnd - seqStart).count();
    cout << " DONE\n";
    cout << "      Crawled: " << seqVisited << " URLs in " << fixed << setprecision(2) << seqDuration / 1000.0 << " seconds\n";
    cout << "      Throughput: " << setprecision(1) << (seqVisited / (seqDuration / 1000.0)) << " pages/sec\n\n";

    cout << "[2/2] Running Concurrent Crawl..." << flush;
    auto conStart = chrono::high_resolution_clock::now();
    WebCrawler conCrawler(true, latencyMs, totalUrls);
    size_t conVisited = conCrawler.crawl_concurrent("http://mock.local/page_0", totalUrls, threadCount);
    auto conEnd = chrono::high_resolution_clock::now();
    double conDuration = chrono::duration<double, milli>(conEnd - conStart).count();
    cout << " DONE\n";
    cout << "      Crawled: " << conVisited << " URLs in " << fixed << setprecision(2) << conDuration / 1000.0 << " seconds\n";
    cout << "      Throughput: " << setprecision(1) << (conVisited / (conDuration / 1000.0)) << " pages/sec\n\n";

    cout << "--------------------------------------------------------\n";
    cout << "                    BENCHMARK RESULTS                   \n";
    cout << "--------------------------------------------------------\n";
    cout << "Sequential Time: " << setprecision(2) << seqDuration / 1000.0 << " seconds\n";
    cout << "Concurrent Time: " << setprecision(2) << conDuration / 1000.0 << " seconds\n";
    
    double speedup = seqDuration / conDuration;
    cout << "Speedup Factor:  " << setprecision(2) << speedup << "x\n";
    cout << "Correctness:     " << (seqVisited == conVisited ? "PASSED (Visited count matches)" : "FAILED (Visited count mismatch!)") << "\n";
    cout << "========================================================\n";

    if (seqVisited == conVisited) {
        cout << "\n>>> SUCCESS: Demonstrated concurrent crawl speedup of " << speedup << "x!\n";
    }
}

void run_live_crawl(const string& startUrl, int maxPages, int threadCount) {
    cout << "========================================================\n";
    cout << "               LIVE WEB CRAWLER INITIATED               \n";
    cout << "========================================================\n";
    cout << "Starting URL: " << startUrl << "\n";
    cout << "Max Pages:    " << maxPages << "\n";
    cout << "Threads:      " << threadCount << "\n\n";

    WebCrawler crawler(false); // Live requests
    
    auto startTime = chrono::high_resolution_clock::now();
    size_t count = crawler.crawl_concurrent(startUrl, maxPages, threadCount);
    auto endTime = chrono::high_resolution_clock::now();
    double duration = chrono::duration<double, milli>(endTime - startTime).count();

    cout << "========================================================\n";
    cout << "                      CRAWL SUMMARY                     \n";
    cout << "========================================================\n";
    cout << "Total Pages Crawled: " << count << "\n";
    cout << "Time Elapsed:        " << fixed << setprecision(2) << duration / 1000.0 << " seconds\n";
    cout << "Throughput:          " << setprecision(1) << (count / (duration / 1000.0)) << " pages/sec\n\n";

    cout << "Visited URLs list:\n";
    auto visited = crawler.get_visited_urls();
    int idx = 1;
    for (const auto& url : visited) {
        cout << "  [" << idx++ << "] " << url << "\n";
    }
    cout << "========================================================\n";
}

int main(int argc, char* argv[]) {
    // Global curl initialization
    HTTPFetcher::global_init();

    bool benchmark = false;
    string startUrl = "";
    int maxPages = -1; // Determined based on mode
    int threads = 8;
    int latencyMs = 1;
    int totalUrls = 10000;

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--benchmark") {
            benchmark = true;
        } else if (arg == "--url" && i + 1 < argc) {
            startUrl = argv[++i];
        } else if (arg == "--max-pages" && i + 1 < argc) {
            maxPages = stoi(argv[++i]);
        } else if (arg == "--threads" && i + 1 < argc) {
            threads = stoi(argv[++i]);
        } else if (arg == "--latency" && i + 1 < argc) {
            latencyMs = stoi(argv[++i]);
        } else if (arg == "--urls" && i + 1 < argc) {
            totalUrls = stoi(argv[++i]);
        } else if (arg == "--help" || arg == "-h") {
            print_usage();
            HTTPFetcher::global_cleanup();
            return 0;
        }
    }

    if (!benchmark && startUrl.empty()) {
        cout << "Error: Must specify either --benchmark or --url <URL>.\n\n";
        print_usage();
        HTTPFetcher::global_cleanup();
        return 1;
    }

    try {
        if (benchmark) {
            if (maxPages == -1) maxPages = totalUrls;
            run_benchmark(maxPages, latencyMs, threads);
        } else {
            if (maxPages == -1) maxPages = 50;
            run_live_crawl(startUrl, maxPages, threads);
        }
    } catch (const exception& ex) {
        cerr << "Fatal Error: " << ex.what() << "\n";
        HTTPFetcher::global_cleanup();
        return 1;
    }

    // Global curl cleanup
    HTTPFetcher::global_cleanup();
    return 0;
}
