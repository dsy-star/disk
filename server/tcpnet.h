#ifndef TCPCLASS_H
#define TCPCLASS_H
#include "INet.h"
#include "packdef.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <map>
#include <mutex>
#include <thread>

class TCPclass:public INet
{
public:
    TCPclass();
    ~TCPclass();
public:
    bool InitNetWork(std::uint32_t dwip = 0,std::uint16_t nport = 8899);//默认参数 服务器ip和端口号
    void UnitNetWork();
    bool SendData(int sockwaitor,std::uint16_t type,const PacketBuffer& payload);
private:
    struct ClientState {
        PacketBuffer receiveBuffer;
    };

    void ThreadSelect();
    bool SendAll(int socketFd,const std::uint8_t* data,std::size_t size);
    bool HandleReadableSocket(int socketFd);
    void RemoveSocket(int socketFd);

    int m_socketlisten;
    std::thread m_selectThread;
    std::atomic_bool m_QuitFlag;
    std::mutex m_socketMutex;
    std::mutex m_sendMutex;
    std::map<int,ClientState> m_clients;
    fd_set m_fdsets;
};

#endif // TCPCLASS_H
