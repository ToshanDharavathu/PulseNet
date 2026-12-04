// AI-assisted educational implementation; see COMPARISON.md.
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <poll.h>
#include <signal.h>
#include <cerrno>
#include <cstdint>
#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <atomic>
#include <string>
#include <stdexcept>
#include <memory>
#include <algorithm>
volatile sig_atomic_t stop_flag=0;
void stop(int){stop_flag=1;}
bool transfer(int fd, void* data, size_t n, bool writing){
    auto* p=static_cast<char*>(data);
    while(n){auto k=writing?send(fd,p,n,0):recv(fd,p,n,0); if(k<0&&errno==EINTR)continue; if(k<=0)return false; p+=k;n-=static_cast<size_t>(k);}return true;
}
void serve(int fd){
    timeval timeout{5,0};
    setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout);
    setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof timeout);
    uint32_t header;
    while(transfer(fd,&header,4,false)){
        auto size=ntohl(header); if(size>65536)break;
        std::vector<char> data(size);
        if(!transfer(fd,data.data(),size,false)||!transfer(fd,&header,4,true)||!transfer(fd,data.data(),size,true))break;
    }close(fd);
}
int main(int argc,char** argv){
    try{
        int port=argc>1?std::stoi(argv[1]):9090;
        std::string mode=argc>2?argv[2]:"pool";
        if(port<0||port>65535||(mode!="pool"&&mode!="thread"))throw std::runtime_error("usage: blocking PORT pool|thread");
        signal(SIGINT,stop);signal(SIGTERM,stop);signal(SIGPIPE,SIG_IGN);
        int listener=socket(AF_INET,SOCK_STREAM,0);if(listener<0)throw std::runtime_error("socket");
        int yes=1;setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof yes);
        sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);addr.sin_port=htons(port);
        if(bind(listener,reinterpret_cast<sockaddr*>(&addr),sizeof addr)<0||listen(listener,256)<0){close(listener);throw std::runtime_error("bind/listen");}
        socklen_t len=sizeof addr;getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&len);
        std::mutex mutex;std::condition_variable cv;std::deque<int> queue;bool closing=false;
        std::vector<std::thread> workers;
        struct Task{std::thread thread;std::shared_ptr<std::atomic<bool>> done;};std::vector<Task> tasks;
        if(mode=="pool")for(int i=0;i<16;++i)workers.emplace_back([&]{while(true){int fd;{std::unique_lock<std::mutex> lock(mutex);cv.wait(lock,[&]{return closing||!queue.empty();});if(closing)return;fd=queue.front();queue.pop_front();}serve(fd);}});
        std::cout<<"READY "<<ntohs(addr.sin_port)<<std::endl;
        while(!stop_flag){
            for(auto it=tasks.begin();it!=tasks.end();){if(it->done->load()){it->thread.join();it=tasks.erase(it);}else ++it;}
            pollfd p{listener,POLLIN,0};if(poll(&p,1,100)<=0)continue;
            int fd=accept(listener,nullptr,nullptr);if(fd<0)continue;
            if(mode=="pool"){{std::lock_guard<std::mutex> lock(mutex);if(queue.size()>=256)close(fd);else queue.push_back(fd);}cv.notify_one();}
            else if(tasks.size()>=256)close(fd);
            else {auto done=std::make_shared<std::atomic<bool>>(false);tasks.push_back({std::thread([fd,done]{serve(fd);done->store(true);}),done});}
        }
        close(listener);{std::lock_guard<std::mutex> lock(mutex);closing=true;for(int fd:queue)close(fd);queue.clear();}cv.notify_all();
        for(auto& w:workers)w.join();
        for(auto& t:tasks)t.thread.join();
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
