//
//  Socket.cpp
//  SocketServer
//
//  Created by Kay Makowsky on 15.06.16.
//  Copyright © 2016 Kay Makowsky. All rights reserved.
//

#include "Socket.h"


Socket::Socket(){
    
}
Socket::Socket(int domain, int type, int protocol)
{
    memset(&address_info, 0, sizeof address_info);
    sock = socket(domain, type , protocol);
    if (sock < 0) {
        //exit(1);
        cerr << "opening socket error: " << strerror(errno) << endl;
    }
    address_info.ai_family = domain;
    address_info.ai_socktype = type;
    address_info.ai_protocol = protocol;
    
    port = "";
    address = "";
}

int Socket::bind(string ip, string port){
    if (address_info.ai_family == AF_UNIX) {
        
        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, ip.c_str(), sizeof(addr.sun_path)-1);
        int status = ::bind(sock, (struct sockaddr*)&addr, sizeof(addr));
        if (status < 0) {
            //exit(1);
            cerr << "bind error: " << strerror(errno) << endl;
        }
        return status;
    }
    
    address = ip;
    this->port = port;
    int status;
    struct addrinfo *res;
    address_info.ai_flags = AI_PASSIVE;
    if ((status = getaddrinfo(ip.c_str(), port.c_str(), &address_info, &res)) != 0) {
        cerr << "bind getaddrinfo error: " << gai_strerror(errno) << endl;
        //exit(1);
        return status;
    }
    address_info.ai_addrlen = res->ai_addrlen;
    address_info.ai_addr = res->ai_addr;

    status = ::bind(sock, address_info.ai_addr, address_info.ai_addrlen);
    freeaddrinfo(res);
    if (status < 0) {
        //exit(1);
        cerr << "bind error: " << strerror(errno) << endl;
    }
    return status;
}

int Socket::connect(string ip, string port, string& local_ip, string& local_port){
    int status = connect(ip, port);
    {
        struct sockaddr_in local_address;
        socklen_t addr_size = sizeof(local_address);
        getsockname(sock, (struct sockaddr *)&local_address, &addr_size);
//        cout << "local ip: " << inet_ntoa(local_address.sin_addr) << ", port: " << ntohs(local_address.sin_port) << endl;
        local_ip = inet_ntoa(local_address.sin_addr);
        local_port = to_string(ntohs(local_address.sin_port));
    }
    return status;
}

int Socket::connect(string ip, string port){
    // 处理Unix域套接字连接
    if (address_info.ai_family == AF_UNIX) {
        
        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, ip.c_str(), sizeof(addr.sun_path)-1);
        int status = ::connect(sock, (struct sockaddr*)&addr, sizeof(addr));
        if (status < 0) {
            //exit(1);
            cerr << "connect error: " << strerror(errno) << endl;
        }
        return status;
    }

    // 保存IP地址和端口信息
    this->address = ip;
    this->port = port;
    struct addrinfo *res;
    int status;
    // 获取地址信息
    if ((status = getaddrinfo(ip.c_str(), port.c_str(), &address_info, &res)) != 0){
        cerr << "connect getaddrinfo error: " << gai_strerror(errno);
        //exit(1);
        return status;
    }
    address_info.ai_addrlen = res->ai_addrlen;
    address_info.ai_addr = res->ai_addr;

    // 尝试建立连接
    status = ::connect(sock, address_info.ai_addr, address_info.ai_addrlen);

    // 检查连接状态，处理连接进行中的情况
    if (status < 0) {
        if(EINPROGRESS == errno) {
            usleep(500000);
            status = ::connect(sock, address_info.ai_addr, address_info.ai_addrlen);
            //exit(1);
            if (status < 0) {
                cerr << "connect error: " << strerror(errno) << endl;
            }
        }
        else
        {
            cerr << "connect error: " << strerror(errno) << endl;
        }
    }

    // 释放地址信息资源
    freeaddrinfo(res);
    return status;
}

//int Socket::connect_udp(string ip, string port)
//{
////    udp_address = ip;
////    udp_port = port;
//    return connect(ip, port);
//}

int Socket::listen(int max_queue){
    int status;
    status = ::listen(sock,max_queue);
    if (status < 0) {
        //exit(1);
        cerr << "listen error: " << strerror(errno) << endl;
    }
    return status;
}

int Socket::accept(Socket** newSocket, string& ip_out, string& port_out){
    struct sockaddr_storage their_addr;
    socklen_t addr_size;
    addr_size = sizeof their_addr;
    int newsock = ::accept(sock, (struct sockaddr *)&their_addr, &addr_size);
    if (newsock < 0) {
        //exit(1);
        cerr << "accept error: " << strerror(errno) << endl;
        return newsock;
    }
    Socket* sck = new Socket(address_info.ai_family,address_info.ai_socktype,address_info.ai_protocol);
    sck->sock = newsock;
    sck->port = port;
    
    char host[NI_MAXHOST];
    int status = getnameinfo((struct sockaddr *)&their_addr, sizeof(their_addr), host, sizeof(host), NULL, 0, NI_NUMERICHOST);
    if (status < 0) {
        //exit(1);
        cerr << "getnameinfo error: " << strerror(errno) << endl;
        return status;
    }
    sck->address = host;
    sck->address_info.ai_family = their_addr.ss_family;
    sck->address_info.ai_addr = (struct sockaddr *)&their_addr;
    auto info = sck->get_remote_ip_port();
    ip_out = info.first;
    port_out = to_string(info.second);
    *newSocket = sck;
    return newsock;
}
int Socket::socket_write(string msg){
//    std::lock_guard<std::mutex> lk(mtx);
    const char * buf = msg.c_str();
    //int len = (int)strlen(buf);
    int len = msg.size();
    int status;
    int offset = 0;
    while(len > 0) {
        status = (int) send(sock, buf, min(524, len), MSG_NOSIGNAL);
        if (status < 0) {
            if(errno == EINTR || errno == EWOULDBLOCK || errno == EAGAIN) {
                cout << "write again, error number: " << status << ", errno: " << errno << endl;
                usleep(5000);
                continue;
            }
            else
            {
                cout << "socket write error number: " << status << ", errno: " << errno << endl;
                return status;
            }
            //exit(1);
            cout << "socket write error number: " << status << ", errno: " << errno << endl;
            break;
        }
        else if(status == 0)
        {
            return status;
        }
        else
        {
            buf += status;
            len -= status;
//            cout << "single send: " << status << endl;
        }

    }
//    if(len < 0)
//    {
//        cout << "socket send data error size: " <<
//    }
    return msg.size() - len;
}

int Socket::socket_write(char* msg, int len)
{
    const char * buf = msg;
//    int len = (int)strlen(buf);
    int status = (int)send(sock, buf, len, 0);
    if (status < 0) {
    //exit(1);
    cerr << "socket write error: " << strerror(errno) << endl;
    }
    return status;
}

int Socket::socket_safe_read(string &buf,int len,int seconds, string& err){
    err.clear();
    buf.clear();
    vector<Socket> reads;
    reads.push_back(*this);
    int count = Socket::select(&reads, NULL, NULL, seconds);
    if(count == 0){
       //No new Connection
        return count;
    }
    else if(count < 0)
    {
        err = "socket read select error return: " + to_string(count) + ", errno: " + to_string(errno);
//        cout << err << endl;
        return 10000 + count;
    }
    char buffer[len];
    bzero(buffer,len);
    int status;
    while(true) {
        status = (int) recv(sock, buffer, len - 1, 0);
        if (status < 0) {
            if(errno == EINTR || errno == EWOULDBLOCK || errno == EAGAIN) {
                cout << "recv again, error number: " << status << ", errno: " << errno << endl;
                usleep(5000);
                continue;
            }
            else {
                err = "socket recv error return: " + to_string(status) + ", errno: " + to_string(errno);
                return status;
            }
            //exit(1);
            cerr << "read error: " << strerror(errno) << endl;
        }
        else if(status == 0)
        {
            err = "socket recv return 0, socket disconnect, return: " + to_string(status) + ", errno: " + to_string(errno);
            return status;
        }
        else
            break;
    }
    if(status > 0) {
        buf = string(buffer, status);
    }

    return status;
}
int Socket::socket_read(string &buf,int len){
    char buffer[len];
    bzero(buffer,len);
    int status;
    while(true) {
        status = (int) recv(sock, buffer, len - 1, 0);
        if (status < 0) {
            if(errno == EINTR || errno == EWOULDBLOCK || errno == EAGAIN) {
                cout << "recv again, error number: " << status << ", errno: " << errno << endl;
                usleep(5000);
                continue;
            }
            else
            {
                cout << "socket recv error number: " << status << ", errno: " << errno << endl;
                break;
            }
            //exit(1);
            cerr << "read error: " << strerror(errno) << endl;
        }
        else
            break;
    }

    if(status > 0) {
        buf = string(buffer, status);
    }
    else
        buf = "";
    return status;
}

int Socket::socket_read(char* buffer,int len){
//    char buffer[len];
//    bzero(buffer,len);
    int read_len = (int)recv(sock, buffer, len, 0);
    int status = read_len;
    if (status < 0) {
        //exit(1);
        cerr << "read error: " << strerror(errno) << endl;
    }
    return status;
}


int Socket::socket_writeTo(string msg, string ip, string port){
    const char * buf = msg.c_str();
    int len = (int)strlen(buf);
    address = ip;
    this->port = port;
    struct addrinfo *res;
    int status;
    if ((status = getaddrinfo(ip.c_str(), port.c_str(), &address_info, &res)) != 0){
        cerr << "socket_writeTo getaddrinfo error: " << gai_strerror(errno) << endl;
        //exit(1);
        return status;
    }
//    udp_address = ip;
//    udp_port = port;

    address_info.ai_addrlen = res->ai_addrlen;
    address_info.ai_addr = res->ai_addr;

    status = (int)sendto(sock, buf, len, 0, address_info.ai_addr, address_info.ai_addrlen);
    freeaddrinfo(res);
    if (status < 0) {
        //exit(1);
        cerr << "writeTo error: " << strerror(errno) << endl;
    }
    return status;
}

int Socket::socket_writeTo(string msg){
//    std::lock_guard<std::mutex> lk(mtx);
    const char * buf = msg.c_str();
//    int len = (int)strlen(buf);
    int len = msg.size();
//    address = ip;
//    this->port = port;

    struct addrinfo *res;
    int status;
    if ((status = getaddrinfo(address.c_str(), port.c_str(), &address_info, &res)) != 0){
        cerr << "socket_writeTo getaddrinfo error: " << gai_strerror(errno) << endl;
        //exit(1);
        return status;
    }


    status = 0;
    while(len > 0) {
        address_info.ai_addrlen = res->ai_addrlen;
        address_info.ai_addr = res->ai_addr;
        int sz = (int) sendto(sock, buf + status, min(len, 1472), 0, address_info.ai_addr, address_info.ai_addrlen);
//        cout << "udp temp send size: " << sz << endl;
        if (sz < 0) {
            //exit(1);

            auto sk = get_remote_ip_port();
            cerr << sk.first << ", " << sk.second << ": writeTo error: " << strerror(errno) << endl;
            status = sz;
            break;
        }
        status += sz;
        len -= sz;
    }
    freeaddrinfo(res);
//    cout << "socke class udp send done: " << status << endl;
    return status;
}


int Socket::socket_readFrom(string &buf, int len){
    char buffer[len];
    bzero(buffer,len);
    struct addrinfo *res;
    int status;
    status = (int)recvfrom(sock, buffer, len-1, 0,address_info.ai_addr, &address_info.ai_addrlen);//MSG_DONTWAIT
    if (status < 0) {
        //exit(1);
        cerr << "readFrom error: " << strerror(errno) << endl;
    }
    if(status > 0) {
        buf = string(buffer, status);
    }
    else
        buf = "";
    return status;
}

pair<string, int> Socket::get_remote_ip_port()
{
    struct sockaddr_in *sin = (struct sockaddr_in *)address_info.ai_addr;
    char ip[INET_ADDRSTRLEN];
    uint16_t port;

    inet_ntop(AF_INET, &(sin->sin_addr), ip, INET_ADDRSTRLEN);
//    inet_ntop(AF_INET, &(ipv4->sin_addr), ipAddress, INET_ADDRSTRLEN);
    port = htons (sin->sin_port);
//    printf ("host %s:%d\n", ip, port);

//    cout << inet_ntoa(sin->sin_addr) << ", " << ntohs(sin->sin_port) << endl;

    return make_pair(string(ip), port);

}


int Socket::socket_readFrom(string &buf, int len, string ip, string port){
    char buffer[len];
    bzero(buffer,len);
    struct addrinfo *res;
    int status;
    if ((status = getaddrinfo(ip.c_str(), port.c_str(), &address_info, &res)) != 0){
        cerr << "socket_readFrom getaddrinfo error: " << gai_strerror(errno) << endl;
        //exit(1);
        return status;
    }
//    {
//        struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;
//        char ipAddress[INET_ADDRSTRLEN];
//        inet_ntop(AF_INET, &(ipv4->sin_addr), ipAddress, INET_ADDRSTRLEN);
//        printf("The IP address is: %s\n", ipAddress);
//    }

    address_info.ai_addrlen = res->ai_addrlen;
    address_info.ai_addr = res->ai_addr;

    status = (int)recvfrom(sock, buffer, len-1, 0,address_info.ai_addr, &address_info.ai_addrlen);
    freeaddrinfo(res);
//    {
////    struct addrinfo *res;   // populated elsewhere in your code
//        struct sockaddr_in *ipv4 = (struct sockaddr_in *) res->ai_addr;
//        char ipAddress[INET_ADDRSTRLEN];
//        inet_ntop(AF_INET, &(ipv4->sin_addr), ipAddress, INET_ADDRSTRLEN);
//        printf("The IP address is: %s\n", ipAddress);
//    }


    if (status < 0) {
        //exit(1);
        cerr << "readFrom error: " << strerror(errno) << endl;
    }
    buf = string(buffer, status);
    auto get = get_remote_ip_port();
    remote_address = get.first;
    remote_port = to_string(get.second);
    return status;
}

int Socket::socket_set_opt(int level, int optname, void* optval){
    unsigned int len = sizeof(int);
    int status = ::setsockopt(sock,level,optname,optval,len);
    if (status < 0) {
        //exit(1);
        cerr << "socket_set_opt error: " << strerror(errno) << endl;
    }
    return status;
}

int Socket::socket_get_opt(int level, int optname, void* optval){
    unsigned int len = sizeof(optval);
    int status = ::getsockopt(sock,level,optname,optval,&len);
    if (status < 0) {
        //exit(1);
        cerr << "socket_get_opt error: " << strerror(errno) << endl;
    }
    return status;
}

int Socket::set_blocking(){
    long status = fcntl(sock, F_GETFL, NULL);
    if (status < 0) {
        //exit(1);
        cerr << "set_blocking(get) error: " << strerror(errno) << endl;
    }
    status &= (~O_NONBLOCK);
    status = fcntl(sock, F_SETFL, status);
    if (status < 0) {
        //exit(1);
        cerr << "set_blocking(set) error: " << strerror(errno) << endl;
    }
    return (int)status;
}

#include <netinet/tcp.h>
int Socket::set_no_delay()
{
    int opt = 1;
    setsockopt (sock, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof( opt ) );
}

int Socket::enable_keepalive()
{
    int yes = 1;
    if(setsockopt(sock, SOL_SOCKET, SO_KEEPALIVE, &yes, sizeof(int)) == -1)
        return 1;

    int idle = 1;
    if(setsockopt(sock, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof(int)) == -1)
        return 2;
    int interval = 1;
    if(setsockopt(sock, IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof(int)) == -1)
        return 3;
    int maxpkt = 3;
    if(setsockopt(sock, IPPROTO_TCP, TCP_KEEPCNT, &maxpkt, sizeof(int)) == -1)
        return 4;
    return 0;
}

int Socket::set_non_blocking(){
    long status = fcntl(sock, F_GETFL, NULL);
    if (status < 0) {
        //exit(1);
        cerr << "set_non_blocking(get) error: " << strerror(errno) << endl;
    }
    status |= O_NONBLOCK;
    status = fcntl(sock, F_SETFL, status);
    if (status < 0) {
        //exit(1);
        cerr << "set_non_blocking(set) error: " << strerror(errno) << endl;
    }

    return (int)status;
}

int Socket::set_reuse_addr(){
    int opt = true;
    int status = setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (char *)&opt, sizeof(opt));
    if (status < 0) {
        //exit(1);
        cerr << "set_reuse_addr(set) error: " << strerror(errno) << endl;
    }
    return (int)status;
}

int Socket::socket_shutdown(int how){
    int status = ::shutdown(sock, how);
    if (status < 0) {
        //exit(1);
        cerr << "shutdown error: " << strerror(errno) << ", errno: " << errno << endl;
    }
    return status;
}

void Socket::close(){
    ::close(sock);
}

int Socket::select(vector<Socket> *reads, vector<Socket> *writes, vector<Socket> *exceptions,int seconds){
    struct timeval tv;
    fd_set readfds;
    fd_set writefds;
    fd_set exceptfds;
    
    tv.tv_sec = seconds;
    tv.tv_usec = 0;
    
    
    FD_ZERO(&readfds);
    
    FD_ZERO(&writefds);
    
    FD_ZERO(&exceptfds);
    
    int maxSock = 0;
    if(reads != NULL){
        for (int i = 0; i < reads->size(); i++) {
            int sockInt = reads->at(i).sock;
            if (sockInt > maxSock) {
                maxSock = sockInt;
            }
            FD_SET(sockInt, &readfds);
        }
    }
    if(writes != NULL){
        for (int i = 0; i < writes->size(); i++) {
            int sockInt = writes->at(i).sock;
            if (sockInt > maxSock) {
                maxSock = sockInt;
            }
            FD_SET(sockInt, &writefds);
        }
    }
    if(exceptions != NULL){
        for (int i = 0; i < exceptions->size(); i++) {
            int sockInt = exceptions->at(i).sock;
            if (sockInt > maxSock) {
                maxSock = sockInt;
            }
            FD_SET(sockInt, &exceptfds);
        }
    }
    
    // Um writefds und exceptfds kümmern wir uns nicht:
    int result = ::select(maxSock+1, &readfds, &writefds, &exceptfds, &tv);
    
    if (result < 0) {
        //exit(1);
        cerr << "socket select error: " << strerror(errno) << endl;
        if(errno == EINTR)
            result = 0;//try select again
            else
        {
            cout << "socket select error number: " << result << ", errno: " << errno << endl;
        }
    }
    if (reads != NULL) {
        for (int i = (int)reads->size()-1; i >= 0; i--) {
            if (!FD_ISSET(reads->at(i).sock, &readfds)) {
                reads->erase(reads->begin()+i);
            }
        }
    }
    if (writes != NULL) {
        for (int i = (int)writes->size()-1; i >= 0; i--) {
            if (!FD_ISSET(writes->at(i).sock, &writefds)) {
                writes->erase(reads->begin()+i);
            }
        }
    }
    if (exceptions != NULL) {
        for (int i = (int)exceptions->size()-1; i >= 0; i--) {
            if (!FD_ISSET(exceptions->at(i).sock, &exceptfds)) {
                exceptions->erase(exceptions->begin()+i);
            }
        }
    }
    return result;
}

string Socket::ipFromHostName(string hostname){
    hostent * record = gethostbyname(hostname.c_str());
    if(record == NULL)
    {
        cerr << "Is unavailable: " << hostname << endl;
        exit(1);
    }
    in_addr * address = (in_addr * )record->h_addr;
    string ip_address = inet_ntoa(* address);
    return ip_address;
}
