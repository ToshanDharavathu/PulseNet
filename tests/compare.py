"""Compare identical closed-loop echo workloads; AI-assisted harness."""
import concurrent.futures as cf
import csv, statistics, subprocess, sys, time
from exercise import connect, frame, receive, test

def run(command, clients, count):
    with subprocess.Popen(command, stdout=subprocess.PIPE, text=True) as proc:
        try:
            ready=proc.stdout.readline().split()
            if not ready or ready[0]!='READY': raise RuntimeError('server failed to start')
            port=int(ready[1])
            if not clients:
                test(port); return
            def worker(i):
                payload=bytes([i%256])*128
                samples=[]
                with connect(port) as s:
                    for _ in range(count):
                        start=time.perf_counter_ns(); s.sendall(frame(payload))
                        if receive(s)!=payload: raise RuntimeError('echo mismatch')
                        samples.append((time.perf_counter_ns()-start)/1000)
                return samples
            start=time.perf_counter()
            with cf.ThreadPoolExecutor(max_workers=clients) as pool:
                samples=sorted(x for batch in pool.map(worker,range(clients)) for x in batch)
            elapsed=time.perf_counter()-start
            return [len(samples),len(samples)/elapsed,statistics.median(samples),samples[int(.95*(len(samples)-1))]]
        finally:
            proc.terminate()
            try: proc.wait(timeout=8)
            except subprocess.TimeoutExpired: proc.kill();proc.wait();raise

def main():
    event,blocking=sys.argv[1:3]
    modes=[('event',[event,'0']),('thread',[blocking,'0','thread']),('pool',[blocking,'0','pool'])]
    if '--test' in sys.argv:
        for _,cmd in modes: run(cmd,0,0)
        return
    w=csv.writer(sys.stdout);w.writerow(['mode','clients','trial','requests','throughput','median_us','p95_us'])
    for trial in range(3):
        for clients in (1,8,32,64,128):
            for name,cmd in modes[trial:]+modes[:trial]:
                w.writerow([name,clients,trial+1,*run(cmd,clients,100)]);sys.stdout.flush()
if __name__=='__main__': main()
