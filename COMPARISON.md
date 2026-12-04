# Server architecture comparison
AI-assisted extension of PulseNet. The same 4-byte network-order length-prefixed echo protocol is used in all modes, with a 64 KiB maximum payload. The original poll server is unchanged.

- Event loop: nonblocking I/O, one event loop.
- Thread per client: blocking I/O, at most 256 tracked workers.
- Fixed pool: 16 workers and a bounded 256-connection waiting queue. Workers hold a connection until EOF or timeout, so queued clients may wait; this is not a request-level pool.

Build from the repository root:

```sh
c++ -std=c++17 -O2 -Wall -Wextra -pthread src/blocking.cpp -o build/blocking
python3 tests/compare.py ./build/pulsenet ./build/blocking --test
python3 tests/compare.py ./build/pulsenet ./build/blocking > comparison.csv
```

Three trials each at 1, 8, 32, 64, 128 client threads, each sending 100 sequential 128-byte requests on localhost. Mode order rotates. Throughput includes connection and client thread setup; request latency excludes connection setup but includes waiting for pool service. This closed-loop Python client can itself limit throughput. No CPU/RSS measurements, external network tests or production capacity claims. Blocking socket timeouts are per operation, not absolute deadlines. Shutdown waits for active handlers; no guarantee against a client continuously sending data. Tests check framing, malformed lengths, and half-close behavior; they do not establish exhaustive concurrency correctness. Record hardware and OS with results.
