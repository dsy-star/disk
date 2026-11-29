#include "tcpnet.h"
#include "kernel.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <iostream>
#include <system_error>
#include <utility>
#include <vector>

using namespace std;

namespace {

bool SetNonBlocking(int socketFd)
{
    const int flags = fcntl(socketFd,F_GETFL,0);
    return flags >= 0 && fcntl(socketFd,F_SETFL,flags | O_NONBLOCK) == 0;
}

} // namespace

TCPclass::TCPclass()
    : m_socketlisten(-1), m_QuitFlag(false) {
    FD_ZERO(&m_fdsets);
}

TCPclass::~TCPclass()
{
    UnitNetWork();
}

bool TCPclass::InitNetWork(std::uint32_t dwip, std::uint16_t nport)
{
    //1、创建套接字。POSIX socket 不需要像 Winsock 一样预先初始化。
    m_socketlisten = socket(AF_INET,SOCK_STREAM,0);
    if(m_socketlisten < 0){
        perror("socket");
        return false;
    }
    int reuseAddress = 1;
    if(setsockopt(m_socketlisten, SOL_SOCKET, SO_REUSEADDR,
                  &reuseAddress, sizeof(reuseAddress)) < 0){
        perror("setsockopt");
        ::close(m_socketlisten);
        m_socketlisten = -1;
        return false;
    }
    if(!SetNonBlocking(m_socketlisten)){
        perror("fcntl");
        ::close(m_socketlisten);
        m_socketlisten = -1;
        return false;
    }
    //2、绑定端口号
    sockaddr_in addrServer{};
    addrServer.sin_family = AF_INET;//地址簇
    addrServer.sin_port = htons(nport);//返回值是一个端口号
    addrServer.sin_addr.s_addr = dwip;//ip地址
    if(bind(m_socketlisten,(sockaddr*)&addrServer,sizeof(addrServer)) < 0){
        perror("bind");
        ::close(m_socketlisten);
        m_socketlisten = -1;
        return false;
    }
    //3、监听
    if(listen(m_socketlisten,128) < 0){//内存中一直监听 非阻塞
        perror("listen");
        ::close(m_socketlisten);
        m_socketlisten = -1;
        return false;
    }
    printf("listen seccuss %d！\n", nport);
    FD_SET(m_socketlisten,&m_fdsets);
    m_QuitFlag.store(true);
    try{
        m_selectThread=thread(&TCPclass::ThreadSelect,this);
    }catch(const system_error& error){
        cerr<<"thread create failed: "<<error.what()<<endl;
        m_QuitFlag.store(false);
        FD_CLR(m_socketlisten,&m_fdsets);
        ::close(m_socketlisten);
        m_socketlisten=-1;
        return false;
    }
    cout<<"thread create success"<<endl;
    return true;
}

void TCPclass::UnitNetWork()
{
    m_QuitFlag.store(false);

    if(m_socketlisten>=0){
        shutdown(m_socketlisten,SHUT_RDWR);
    }
    {
        lock_guard<mutex> lock(m_socketMutex);
        for(const auto& client:m_clients){
            shutdown(client.first,SHUT_RDWR);
        }
    }

    if(m_selectThread.joinable()){
        m_selectThread.join();
    }

    lock_guard<mutex> lock(m_socketMutex);
    for(const auto& client:m_clients){
        ::close(client.first);
    }
    m_clients.clear();
    FD_ZERO(&m_fdsets);

    if(m_socketlisten>=0){
        ::close(m_socketlisten);
        m_socketlisten=-1;
    }
}

bool TCPclass::SendAll(int socketFd,const std::uint8_t* data,std::size_t size)
{
    std::size_t sentSize=0;
    while(sentSize<size){
        ssize_t sent=send(socketFd,data+sentSize,size-sentSize,MSG_NOSIGNAL);
        if(sent>0){
            sentSize+=static_cast<std::size_t>(sent);
            continue;
        }
        if(sent<0 && errno==EINTR) continue;
        return false;
    }
    return true;
}

bool TCPclass::SendData(int sockwaitor,std::uint16_t type,const PacketBuffer& payload)
{
    if(sockwaitor<0 || payload.size()>NetProtocol::MAX_PAYLOAD_SIZE) return false;

    PacketBuffer header;
    if(!NetProtocol::EncodeFrameHeader(type,static_cast<std::uint32_t>(payload.size()),header)) return false;
    lock_guard<mutex> lock(m_sendMutex);
    return SendAll(sockwaitor,header.data(),header.size()) &&
           (payload.empty() || SendAll(sockwaitor,payload.data(),payload.size()));
}

void TCPclass::RemoveSocket(int socketFd)
{
    {
        lock_guard<mutex> lock(m_socketMutex);
        FD_CLR(socketFd,&m_fdsets);
        m_clients.erase(socketFd);
    }
    ::close(socketFd);
}

void TCPclass::ThreadSelect()
{
    while(m_QuitFlag.load()){
        fd_set fdtemp;
        timeval tv{};
        tv.tv_usec=100000;

        int maxSocket;
        {
            lock_guard<mutex> lock(m_socketMutex);
            fdtemp=m_fdsets;
            maxSocket=m_socketlisten;
            for(const auto& client:m_clients){
                if(client.first>maxSocket){
                    maxSocket=client.first;
                }
            }
        }

        int readyCount = select(maxSocket + 1,&fdtemp,nullptr,nullptr,&tv);
        if(readyCount < 0){
            if(errno == EINTR){
                continue;
            }
            perror("select");
            break;
        }
        if(readyCount == 0){
            continue;
        }
        if(!m_QuitFlag.load()){
            break;
        }

        if(FD_ISSET(m_socketlisten,&fdtemp)){
            sockaddr_in addrclient{};
            socklen_t addrLen=sizeof(addrclient);
            int sockwaitor = accept(m_socketlisten,(sockaddr*)&addrclient,&addrLen);
            if(sockwaitor >= 0){
                if(sockwaitor >= FD_SETSIZE){
                    cerr<<"client socket exceeds FD_SETSIZE: "<<sockwaitor<<endl;
                    ::close(sockwaitor);
                }else{
                    if(!SetNonBlocking(sockwaitor)){
                        perror("fcntl");
                        ::close(sockwaitor);
                        continue;
                    }
                    cout<<"Client ip:"<<inet_ntoa(addrclient.sin_addr)
                        <<" port:"<<ntohs(addrclient.sin_port)<<endl;
                    lock_guard<mutex> lock(m_socketMutex);
                    m_clients.emplace(sockwaitor,ClientState{});
                    FD_SET(sockwaitor,&m_fdsets);
                }
            }else if(errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK){
                perror("accept");
            }
        }

        vector<int> readySockets;
        {
            lock_guard<mutex> lock(m_socketMutex);
            for(const auto& client:m_clients){
                if(FD_ISSET(client.first,&fdtemp)){
                    readySockets.push_back(client.first);
                }
            }
        }

        for(int sockWaitor:readySockets){
            if(!HandleReadableSocket(sockWaitor)) RemoveSocket(sockWaitor);
        }
    }
}

bool TCPclass::HandleReadableSocket(int socketFd)
{
    std::uint8_t readBuffer[64 * 1024];
    for(;;){
        const ssize_t received = recv(socketFd,readBuffer,sizeof(readBuffer),0);
        if(received > 0){
            lock_guard<mutex> lock(m_socketMutex);
            auto client = m_clients.find(socketFd);
            if(client == m_clients.end()) return false;
            if(client->second.receiveBuffer.size() + static_cast<std::size_t>(received) >
               NetProtocol::HEADER_SIZE + NetProtocol::MAX_PAYLOAD_SIZE){
                cerr<<"protocol receive buffer exceeds limit"<<endl;
                return false;
            }
            client->second.receiveBuffer.insert(client->second.receiveBuffer.end(),
                                                readBuffer,readBuffer + received);
        }else if(received == 0){
            return false;
        }else if(errno == EINTR){
            continue;
        }else if(errno == EAGAIN || errno == EWOULDBLOCK){
            break;
        }else{
            return false;
        }
    }

    std::vector<std::pair<std::uint16_t,PacketBuffer>> frames;
    {
        lock_guard<mutex> lock(m_socketMutex);
        auto client = m_clients.find(socketFd);
        if(client == m_clients.end()) return false;
        PacketBuffer& buffer = client->second.receiveBuffer;
        while(buffer.size() >= NetProtocol::HEADER_SIZE){
            NetProtocol::FrameHeader header;
            if(!NetProtocol::DecodeFrameHeader(buffer.data(),NetProtocol::HEADER_SIZE,header)){
                cerr<<"invalid protocol header"<<endl;
                return false;
            }
            const std::size_t frameSize = NetProtocol::HEADER_SIZE + header.payloadSize;
            if(frameSize > NetProtocol::HEADER_SIZE + NetProtocol::MAX_PAYLOAD_SIZE){
                cerr<<"protocol payload length exceeds limit"<<endl;
                return false;
            }
            if(buffer.size() < frameSize) break;
            PacketBuffer payload(buffer.begin() + NetProtocol::HEADER_SIZE,
                                 buffer.begin() + frameSize);
            frames.emplace_back(header.type,std::move(payload));
            buffer.erase(buffer.begin(),buffer.begin() + frameSize);
        }
    }

    for(auto& frame:frames){
        Kernel::GetKernel()->dealData(socketFd,frame.first,frame.second);
    }
    return true;
}

