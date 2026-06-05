#ifndef KERNEL_H
#define KERNEL_H
#pragma once
#include "../TcpNet/tcpnet.h"
#include <iostream>
#include "IKernel.h"
#include "packdef.h"

//#include "../TcpNet/tcpnet.h"

#include <QObject>

class Kernel : public QObject, public IKernel
{
    Q_OBJECT
public:
    explicit Kernel(QObject *parent = nullptr);
    ~Kernel();
public:
    virtual bool Connect(const char* szip="127.0.0.1",short nport = 8899);
    virtual void DisConnect();
    virtual bool SendData(const char* szbuf,int nLen);
    virtual void DealData(const char *szbuf);


signals:
    void LoginRs(const char *szbuf);
    void RegisterRs(const char *szbuf);
    void GetFileListRs(const char *szbuf);
    void UploadFileInfoRs(const char* szbuf);
    void SelectFileRs(const char* szbuf);
    void SharedLinkRs(const char* szbuf);
    void GetLinkRs(const char* szbuf);
    void DownloadFileRs(const char* szbuf);
private:
    INet* m_pNet;
};

#endif // KERNEL_H
