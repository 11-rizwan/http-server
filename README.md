# HTTP Server in C++ (from Scratch)

A multithreaded HTTP/1.1 server written in C++ on top of raw Winsock2 sockets, with no web framework. It started as a single-threaded server and was then profiled and optimized step by step, measuring each change with [bombardier](https://github.com/codesenberg/bombardier).

## Features

- Raw TCP socket lifecycle: `socket`, `bind`, `listen`, `accept`
- Request parsing: reads until the end of the headers (`\r\n\r\n`) in a separate HTTP parser module
- Valid HTTP/1.1 responses: status line, `Content-Type`, `Content-Length`, body
- Partial-write handling: loops on `send` until the whole response is written
- Thread pool: the accept loop hands each client to a fixed set of worker threads
- Persistent connections (keep-alive): many requests per connection, with a receive timeout so idle clients do not hold a worker forever
- In-memory caching: the HTML page is loaded once at startup, not read from disk per request
- Error handling for socket and request failures
- A companion C++ test client

## Performance

All runs: Windows, localhost, one static HTML page (about 43 KB), bombardier running on the same machine. Every run returned only `2xx` responses (0 errors).

| Stage | Test | Requests/sec (avg) | Avg latency | Throughput |
|---|---|---|---|---|
| Single-threaded baseline | 1,000 requests, 10 connections | 775 | 13.00 ms | 34 MB/s |
| Thread pool | 100,000 requests, 12 connections | 2,776 to 3,346 | 3.6 to 4.3 ms | 124 to 149 MB/s |
| Thread pool + Release build (`-O2`) | 10,00,000 requests, 12 connections | 77,884 | 3.08 ms | 3.46 GB/s |
| + keep-alive (persistent connections) + few optimization| 10,00,000 requests, 12 connections | **~1,46,000** | **78.6 µs** | **6.18 GB/s** |

Peak in the final run: 167,611 requests/sec. That is about 100x the baseline throughput.

### How to read these numbers

- The baseline was measured with a smaller test (1,000 requests, 10 connections) than the later runs, so the first row is not a perfect like-for-like comparison.
- The server and the load tool share the same CPU, and the test runs over the loopback interface. Real network results will be lower.
- Results vary from run to run. The 2,776 to 3,346 range comes from two separate runs.
- It serves one cached static page. It is not a production web server.

### What made the biggest difference

Keep-alive. Before it, every request paid for a new TCP connection. Reusing connections removed that cost and took throughput from about 3,900 to about 77,900 requests/sec.

## Build

Requires a Windows machine with a C++17 (or newer) compiler. With MinGW g++:

```
g++ -O2 -std=c++23 server.cpp -o server_release.exe -lws2_32 -pthread
```

With MSVC (run from "x64 Native Tools Command Prompt for VS"):

```
cl /O2 /EHsc /std:c++latest server.cpp /link ws2_32.lib
```

Use an optimized build (`-O2` or `/O2`) before benchmarking. Debug builds are much slower.

## Run

```
.\server_release.exe
```

Then open `http://127.0.0.1:8080` in a browser.

## Benchmark

Install [bombardier](https://github.com/codesenberg/bombardier), then:

```
bombardier -c 12 -n 100000 http://127.0.0.1:8080
bombardier -c 12 -d 30s http://127.0.0.1:8080
```

Make sure the worker pool has at least as many threads as the number of connections you test with (`-c`). With keep-alive, each connection occupies one worker while it is open.

## Design notes

- **Thread pool, not thread-per-connection:** a fixed number of workers avoids creating and destroying a thread for every client.
- **Keep-alive and the pool:** a worker serves one connection until the client closes it or the 5-second receive timeout fires. This is why the pool size must cover the expected concurrent connections.
- **Partial writes:** `send` can write fewer bytes than requested, so the server loops until the full response is sent.

## Limitations and future work

- Windows only (Winsock2). A POSIX or `epoll` version would make it portable.
- A worker is tied to a connection while it is open. An event-driven design (IOCP on Windows or `epoll` on Linux) would handle many more idle connections with few threads.
- Serves a single cached page. No routing, static file serving or HTTPS yet.
- Basic request parsing: no support for request bodies, chunked encoding or pipelining edge cases.

## Test machine

CPU: Ryzen 5 8645HS | RAM: 16 | OS: Windows 11 | Compiler: g++
