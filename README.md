# PulseNet

A portable POSIX TCP echo server prototype using nonblocking sockets and a poll-based event loop. The repository owner built, tested, benchmarked and published it.

## Protocol and architecture

Each message contains a four-byte unsigned big-endian payload length followed by up to 65,536 bytes. The server binds to localhost only and echoes complete frames. Each connection has independent input and output buffers; partial reads and writes are handled. Read interest is suppressed when pending output exceeds half the queue limit; clients exceeding the hard queue limit are disconnected. The event loop scans active descriptors with poll, so descriptor scanning costs O(number of connections). A maximum of 1,024 active connections is enforced. SIGINT/SIGTERM stops accepting work and closes sockets (not a draining shutdown).

## Build, test and reproduce

Requires CMake, a C++17 POSIX compiler and Python 3.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
python3 tests/exercise.py ./build/pulsenet --bench
```

Tests check fragmented frames, coalesced frames, empty payloads, maximum size, oversized frame rejection, half-close and concurrent echo integrity. The load experiment uses 128-byte messages and 1, 8 and 32 clients, each issuing 300 closed-loop requests, repeated three times. It reports throughput and median/p95 round-trip latency. Results include Python client and local OS scheduling overhead; they are not production capacity claims. No external networking, authentication, TLS or epoll/kqueue implementation is included. The separate blocking server adds thread-per-client and fixed-pool modes.


## Local benchmark (December 4, 2026)
Apple M2, 8 CPU cores, 8 GiB RAM, macOS 27.0 (26A428), Apple Clang 21.0.0. Measurements reproduced locally on December 4, 2026. CMake Release, Python 3.12.7. Integration suite passed. Median of three per-run throughput and latency statistics (not pooled latency):

| Clients | requests/s | median RTT (µs) | p95 RTT (µs) |
|---:|---:|---:|---:|
| 1 | 33070.9 | 26.3 | 29.9 |
| 8 | 29495.1 | 242.8 | 496.4 |
| 32 | 26530.5 | 1052.8 | 2318.5 |

See [raw results](mac_results.csv).

## Architecture comparison
See [three-mode benchmark](COMPARISON.md) for 45 trials across 1–128 clients and [raw results](comparison.csv). The comparison requires the separate blocking executable; the original CMake CI does not establish coverage of that executable.
