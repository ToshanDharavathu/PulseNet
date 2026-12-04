"""Integration tests and closed-loop localhost load benchmark."""
import argparse, concurrent.futures, socket, struct, subprocess, time, statistics

def frame(data): return struct.pack('!I',len(data))+data

def read_exact(s,n):
    out=bytearray()
    while len(out)<n:
        chunk=s.recv(n-len(out))
        if not chunk: raise EOFError('connection closed')
        out.extend(chunk)
    return bytes(out)

def receive(s): return read_exact(s,struct.unpack('!I',read_exact(s,4))[0])
def connect(port): return socket.create_connection(('127.0.0.1',port),timeout=10)
def test(port):
    with connect(port) as s:
        data=frame(b'fragmented')
        for b in data: s.sendall(bytes([b]))
        assert receive(s)==b'fragmented'
        s.sendall(frame(b'one')+frame(b'two')+frame(b''))
        assert [receive(s) for _ in range(3)]==[b'one',b'two',b'']
        s.sendall(frame(b'x'*65536)); assert receive(s)==b'x'*65536
        s.shutdown(socket.SHUT_WR); assert s.recv(1)==b''
    with connect(port) as s:
        s.sendall(struct.pack('!I',65537)); assert s.recv(1)==b''
    with connect(port) as s:
        s.sendall(frame(b'healthy')); assert receive(s)==b'healthy'
    print('Protocol integration tests passed')

def benchmark(port,clients,requests):
    def worker(i):
        times=[]; payload=bytes([i%256])*128
        with connect(port) as s:
            for _ in range(requests):
                t=time.perf_counter_ns(); s.sendall(frame(payload)); assert receive(s)==payload
                times.append((time.perf_counter_ns()-t)/1000)
        return times
    start=time.perf_counter()
    with concurrent.futures.ThreadPoolExecutor(max_workers=clients) as pool:
        samples=sorted(t for batch in pool.map(worker,range(clients)) for t in batch)
    elapsed=time.perf_counter()-start
    print(f'clients={clients}, requests={len(samples)}, throughput={len(samples)/elapsed:.1f}/s, median_us={statistics.median(samples):.1f}, p95_us={samples[int(.95*(len(samples)-1))]:.1f}')

if __name__=='__main__':
    p=argparse.ArgumentParser(); p.add_argument('server'); p.add_argument('--bench',action='store_true'); a=p.parse_args()
    with subprocess.Popen([a.server,'0'],stdout=subprocess.PIPE,text=True) as proc:
        try:
            ready=proc.stdout.readline().split(); assert ready[0]=='READY',ready
            port=int(ready[1]); test(port); benchmark(port,8,100)
            if a.bench:
                for _ in range(3):
                    for clients in (1,8,32): benchmark(port,clients,300)
        finally: proc.terminate(); proc.wait(timeout=5)
