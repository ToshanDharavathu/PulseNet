// AI-generated learning scaffold; see README for attribution and scope.
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <poll.h>
#include <fcntl.h>
#include <signal.h>
#include <cerrno>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include <cstring>
#include <algorithm>
constexpr size_t MAX_FRAME=65536, MAX_QUEUE=262144;
volatile sig_atomic_t stopping=0;
void stop(int){stopping=1;}
struct Client { std::string input, output; bool eof=false; };
bool nonblocking(int fd){int f=fcntl(fd,F_GETFL,0); return f>=0 && fcntl(fd,F_SETFL,f|O_NONBLOCK)==0;}
bool parse(Client& c){
    size_t pos=0;
    while(c.input.size()-pos>=4){
        uint32_t net; std::memcpy(&net,c.input.data()+pos,4); size_t len=ntohl(net);
        if(len>MAX_FRAME) return false;
        if(c.input.size()-pos<4+len) break;
        if(c.output.size()+4+len>MAX_QUEUE) return false;
        c.output.append(c.input,pos,4+len); pos+=4+len;
    }
    c.input.erase(0,pos); return c.input.size()<=MAX_FRAME+4;
}
int main(int argc,char** argv){
    try {
        int port=argc>1?std::stoi(argv[1]):9090;
        if(port<0||port>65535) throw std::runtime_error("invalid port");
        signal(SIGINT,stop); signal(SIGTERM,stop); signal(SIGPIPE,SIG_IGN);
        int listener=socket(AF_INET,SOCK_STREAM,0); if(listener<0) throw std::runtime_error("socket");
        int yes=1; setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof yes);
        sockaddr_in addr{}; addr.sin_family=AF_INET; addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK); addr.sin_port=htons(port);
        if(bind(listener,reinterpret_cast<sockaddr*>(&addr),sizeof addr)<0||listen(listener,128)<0||!nonblocking(listener)){close(listener);throw std::runtime_error("bind/listen");}
        socklen_t alen=sizeof addr; getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&alen);
        std::cout<<"READY "<<ntohs(addr.sin_port)<<std::endl;
        std::unordered_map<int,Client> clients;
        while(!stopping){
            std::vector<pollfd> fds{{listener,POLLIN,0}};
            for(auto& [fd,c]:clients) fds.push_back({fd,static_cast<short>((!c.eof&&c.output.size()<MAX_QUEUE/2?POLLIN:0)|(!c.output.empty()?POLLOUT:0)),0});
            int result=poll(fds.data(),fds.size(),200); if(result<0){if(errno==EINTR)continue;break;}
            if(fds[0].revents&POLLIN){for(int i=0;i<64;++i){int fd=accept(listener,nullptr,nullptr);if(fd<0)break;if(clients.size()>=1024||!nonblocking(fd))close(fd);else clients.emplace(fd,Client{});}}
            for(size_t i=1;i<fds.size();++i){auto [fd,events,revents]=fds[i]; (void)events; auto& c=clients.at(fd); bool ok=!(revents&(POLLERR|POLLNVAL));
                if(ok&&(revents&(POLLIN|POLLHUP))&&!c.eof){char buf[8192]; ssize_t n=recv(fd,buf,sizeof buf,0); if(n>0){c.input.append(buf,static_cast<size_t>(n));ok=parse(c);}else if(n==0){c.eof=true;ok=c.input.empty();}else if(errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR)ok=false;}
                if(ok&&(revents&POLLOUT)&&!c.output.empty()){ssize_t n=send(fd,c.output.data(),c.output.size(),0);if(n>0)c.output.erase(0,static_cast<size_t>(n));else if(n<0&&errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR)ok=false;}
                if(!ok||(c.eof&&c.output.empty())){close(fd);clients.erase(fd);}
            }
        }
        for(auto& [fd,c]:clients){(void)c;close(fd);}close(listener);
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
