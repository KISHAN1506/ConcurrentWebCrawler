# Concurrent Web Crawler in C++17

A highly optimized, concurrent web crawler built from scratch in C++17. The project implements custom concurrency primitives, including a thread-safe task queue and a thread pool, avoiding reliance on heavy external runtime abstractions. It integrates `libcurl` for live network fetching and contains a simulated mock networking harness to execute high-throughput benchmarking.

---

## Performance Benchmark

By decoupling network operations from worker threads using concurrent scheduling, the crawler achieves a massive speedup over sequential crawlers:

* **Test Environment**: 10,000 URLs, 1ms simulated latency, 8 worker threads.
* **Sequential BFS Crawl**: **13.92 seconds** (Throughput: ~718 pages/sec)
* **Concurrent Crawl**: **1.74 seconds** (Throughput: ~5,747 pages/sec)
* **Speedup Achieved**: **8.00×** (Correctness verified: identical visited URL counts)

---

## Features

- **Custom Thread Pool**: Manages a configurable pool of worker threads (default: 8) using `std::thread`, avoiding the overhead of thread creation on every task.
- **Thread-Safe Queue**: Provides a synchronized queue for scheduling links utilizing `std::mutex` and `std::condition_variable` to orchestrate producer/consumer threads.
- **Graceful Shutdown**: Implements safe pool termination using `std::atomic<bool>` state flags, ensuring all active jobs finish and workers are joined cleanly without leaks.
- **Mock Network Harness**: Includes an in-memory page generation engine that creates a fully connected directed graph of arbitrary size. Emulates network delay with configurable latency, enabling stress testing without hitting external rate limits.
- **Regex HTML Parsing & Normalization**: Uses standard regular expressions to parse absolute/relative links (`href` attributes), strips target fragments (`#section`), and translates root-relative paths.

---

## Directory Structure

```
├── ThreadSafeQueue.hpp   # Thread-safe FIFO task queue template
├── ThreadPool.hpp/cpp    # Custom thread pool manager
├── HTTPFetcher.hpp/cpp   # libcurl wrapper & mock crawler environment
├── HTMLParser.hpp/cpp    # HTML link regex extraction & URL normalization
├── WebCrawler.hpp/cpp    # Sequential & Concurrent Crawler orchestrator
├── main.cpp              # CLI program entry point & benchmark runner
├── Makefile              # Compiler and compilation recipes
└── README.md             # Project documentation
```

---

## Build Prerequisites

To compile the crawler, ensure you have standard C++ compilation tools and `libcurl` installed:
- **Compiler**: GCC (v7+) or Clang (supporting `-std=c++17`)
- **Libraries**: `libcurl` (Pre-installed with macOS Command Line Developer Tools)

---

## Compilation

Build the release-optimized executable utilizing the provided Makefile:

```bash
# Clean and compile in parallel
make clean && make -j4
```

This generates a release executable named `crawler` built with `-O3` optimizations.

---

## Command Line Interface Usage

### 1. Run the Concurrency Benchmark
Test the performance comparison between the sequential and concurrent crawler over 10,000 mock pages with a 1ms simulated delay:
```bash
./crawler --benchmark --urls 10000 --latency 1
```

### 2. Crawl a Live Website
Execute a concurrent recursive crawl on a live domain, capped at a maximum page limit:
```bash
./crawler --url https://quotes.toscrape.com/ --max-pages 25 --threads 4
```

### CLI Arguments

| Option | Description | Default |
| :--- | :--- | :--- |
| `--benchmark` | Run the sequential vs concurrent benchmark run. | `false` |
| `--url <URL>` | Start URL for a live web crawl. | `""` |
| `--max-pages <N>` | Upper bound of pages to crawl before halting. | `50` (live), `10000` (benchmark) |
| `--threads <T>` | Size of worker threads in the ThreadPool. | `8` |
| `--latency <ms>` | Simulated latency per mock request in milliseconds. | `1` |
| `--urls <N>` | Total mock pages generated for the benchmark graph. | `10000` |
| `--help`, `-h` | Display usage instructions. | - |
