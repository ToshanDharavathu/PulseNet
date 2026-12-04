# PulseNet

A portable POSIX TCP echo server prototype using nonblocking sockets and a poll-based event loop. Initial implementation generated with AI as a learning scaffold. The repository owner should document their own subsequent contributions and measurements separately.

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

Tests check fragmented frames, coalesced frames, empty payloads, maximum size, oversized frame rejection, half-close and concurrent echo integrity. The load experiment uses 128-byte messages and 1, 8 and 32 clients, each issuing 300 closed-loop requests, repeated three times. It reports throughput and median/p95 round-trip latency. Results include Python client and local OS scheduling overhead; they are not production capacity claims. No external networking, authentication, TLS, thread pool or epoll/kqueue implementation is included yet.

## Next engineering milestones

Implement a blocking thread-per-client comparison, document equivalent workload conditions, test slow consumers and graceful draining, and compare event-loop scalability. Preserve attribution and record real contributions in ordinary commits.
