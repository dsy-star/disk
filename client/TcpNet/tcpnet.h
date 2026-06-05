#ifndef TCPNET_H
#define TCPNET_H
#pragma once
#include <winsock2.h>
#include "./INet.h"
#include <Kernel/IKernel.h>
#include <iostream>
using namespace std;
class TcpNet:public INet
{
public:
    TcpNet(IKernel* pKernel);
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

    IKernel* m_pKernel;
};

#endif // TCPNET_H
