#ifndef TCPNET_H
#define TCPNET_H
#include <winsock2.h>
#include <iostream>
using namespace std;
class TcpNet
{
public:
    TcpNet();
    ~TcpNet();
public:
    bool ConnectServer(const char* szip = "127.0.0.1", short nport = 8899);
    void disConnectServer();
    bool SendData(const char* szbuf,int nLen);
    void RecvData();

    static DWORD WINAPI ThreadRecv(LPVOID lp);
private:
    SOCKET sockClient;
    bool m_bQuitFlag;
    HANDLE m_hThread;
};

#endif // TCPNET_H
