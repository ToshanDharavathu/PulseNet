# Reference run (assistant Linux environment)

Not a user measurement. Closed-loop localhost, 128-byte frames; no explicit warmup. Three repetitions, per-run median and p95. Compiler:
g++ (Debian 14.2.0-19) 14.2.0

```text
Protocol integration tests passed
clients=8, requests=800, throughput=26303.2/s, median_us=184.3, p95_us=640.8
clients=1, requests=300, throughput=37366.8/s, median_us=20.2, p95_us=45.6
clients=8, requests=2400, throughput=19533.7/s, median_us=267.9, p95_us=866.2
clients=32, requests=9600, throughput=15625.3/s, median_us=1649.8, p95_us=4603.3
clients=1, requests=300, throughput=31351.9/s, median_us=27.1, p95_us=47.7
clients=8, requests=2400, throughput=26570.6/s, median_us=242.5, p95_us=652.9
clients=32, requests=9600, throughput=16123.9/s, median_us=1649.5, p95_us=4388.0
clients=1, requests=300, throughput=43470.9/s, median_us=18.5, p95_us=34.3
clients=8, requests=2400, throughput=28143.7/s, median_us=222.7, p95_us=629.6
clients=32, requests=9600, throughput=17162.1/s, median_us=1545.7, p95_us=4048.5
```
