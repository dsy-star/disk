#include "tcpnet.h"

TcpNet::TcpNet(IKernel* pKernel) {
    m_bQuitFlag = true;
    m_hThread = 0;
    m_pKernel = pKernel;
}

TcpNet::~TcpNet()
{
    closesocket(sockClient);
    WSACleanup();
}

bool TcpNet::ConnectServer(const char *szip, short nport)
{
    WORD wVersionRequested;
    WSADATA wsaData;
    int err;

    wVersionRequested = MAKEWORD(2, 2);

    err = WSAStartup(wVersionRequested, &wsaData);
    if (err != 0) {
        printf("WSAStartup failed with error: %d\n", err);
        return false;
    }

    if (LOBYTE(wsaData.wVersion) != 2 || HIBYTE(wsaData.wVersion) != 2) {
        printf("Could not find a usable version of Winsock.dll\n");
        WSACleanup();
        return false;
    }
    else
        printf("client The Winsock 2.2 dll was found okay\n");
    //2
    sockClient = socket(AF_INET,SOCK_STREAM,0);      //tcp
    if(sockClient == INVALID_SOCKET){
        printf("socket err\n");
        closesocket(sockClient);
        WSACleanup();
        return false;
    }
    //3
    //指明连接的是哪一个服务器
    sockaddr_in addrserver;
    addrserver.sin_family = AF_INET;
    addrserver.sin_port = htons(nport);    //端口号
    addrserver.sin_addr.S_un.S_addr = inet_addr(szip);   //指明接收者的ip地址
    if(SOCKET_ERROR == connect(sockClient,(sockaddr*)&addrserver,sizeof(addrserver))){
        printf("connect err\n");
        closesocket(sockClient);
        WSACleanup();
        return false;
    }
    //为recv 创建线程
    m_hThread = CreateThread(0,0,&ThreadRecv,this,0,0);
    return true;
}

void TcpNet::disConnectServer()
{
    m_bQuitFlag = false;
    if(m_hThread){
        if(WaitForSingleObject(m_hThread,100) == WAIT_TIMEOUT){
            TerminateThread(m_hThread,-1);
            CloseHandle(m_hThread);
            m_hThread = 0;
        }
    }
}

bool TcpNet::SendData(const char *szbuf, int nLen)
{
    //校验参数
    if(!szbuf || nLen <= 0){
        return false;
    }
    //包大小
    if(send(sockClient,(char*)&nLen,sizeof(int),0)<=0)
        return false;
    //包内容
    if(send(sockClient,szbuf,nLen,0)<=0)
        return false;
    return true;
}

void TcpNet::RecvData()
{
    int nPackageSize;
    //先接收包大小
    int nRecvNum = recv(sockClient,(char*)&nPackageSize,sizeof(int),0);

    if(nRecvNum<=0){
        closesocket(sockClient);
        return;
    }
    //再接收包内容
    char *pszbuf = new char[nPackageSize];
    int noffset = 0;
    while(nPackageSize){
        nRecvNum = recv(sockClient,pszbuf + noffset,nPackageSize,0);
        noffset += nRecvNum;
        nPackageSize -= nRecvNum;
    }
    //cout<<pszbuf<<endl;
    m_pKernel->DealData(pszbuf);
    delete[] pszbuf;
    pszbuf = nullptr;
}

DWORD TcpNet::ThreadRecv(LPVOID lp)
{
    TcpNet* pthis = (TcpNet*)lp;
    while(pthis->m_bQuitFlag){
        pthis->RecvData();
    }
    return 0;
}
