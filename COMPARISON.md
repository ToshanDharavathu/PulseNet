# Server architecture comparison
The same 4-byte network-order length-prefixed echo protocol is used in all modes, with a 64 KiB maximum payload. The original poll server is unchanged.

- Event loop: nonblocking I/O, one event loop.
- Thread per client: blocking I/O, at most 256 tracked workers.
- Fixed pool: 16 workers and a bounded 256-connection waiting queue. Workers hold a connection until EOF or timeout, so queued clients may wait; this is not a request-level pool.

Build from the repository root:

```sh
c++ -std=c++17 -O2 -Wall -Wextra -pthread src/blocking.cpp -o build/blocking
python3 tests/compare.py ./build/pulsenet ./build/blocking --test
python3 tests/compare.py ./build/pulsenet ./build/blocking > comparison.csv
```

Three trials each at 1, 8, 32, 64, 128 client threads, each sending 100 sequential 128-byte requests on localhost. Mode order rotates. Throughput includes connection and client thread setup; request latency excludes connection setup but includes waiting for pool service after a request is sent, but excludes any waiting outside the timed request interval. This closed-loop Python client can itself limit throughput. No CPU/RSS measurements, external network tests or production capacity claims. Blocking socket timeouts are per operation, not absolute deadlines. Shutdown waits for active handlers; no guarantee against a client continuously sending data. Tests check framing, malformed lengths, and half-close behavior; they do not establish exhaustive concurrency correctness. Apple M2, 8 CPU cores, 8 GiB RAM, macOS 27.0 (26A428), Apple Clang 21.0.0. Measurements reproduced locally on December 4, 2026.

## Local results
Median of three per-trial statistics (not pooled percentiles).

| Mode | Clients | Requests/s | Median RTT (µs) | p95 RTT (µs) |
|---|---:|---:|---:|---:|
| event | 1 | 21624.3 | 27.5 | 35.6 |
| thread | 1 | 18986.3 | 32.8 | 40.4 |
| pool | 1 | 19149.4 | 35.6 | 44.0 |
| event | 8 | 25978.8 | 242.0 | 502.9 |
| thread | 8 | 27219.4 | 236.7 | 514.8 |
| pool | 8 | 26980.2 | 249.4 | 511.0 |
| event | 32 | 23832.3 | 1121.7 | 2418.4 |
| thread | 32 | 24611.7 | 1063.2 | 2377.6 |
| pool | 32 | 25819.2 | 519.2 | 1128.0 |
| event | 64 | 24086.2 | 2212.7 | 5094.4 |
| thread | 64 | 24235.3 | 2169.0 | 5108.5 |
| pool | 64 | 25334.6 | 545.1 | 1175.8 |
| event | 128 | 23740.4 | 4536.2 | 10450.0 |
| thread | 128 | 23664.3 | 4503.2 | 10367.4 |
| pool | 128 | 26166.6 | 544.5 | 1146.3 |

See [raw results](comparison.csv). No claim of lower end-to-end latency: connection queueing and client scheduling are not fully captured by per-request RTT.
