#ifndef KERNEL_H
#define KERNEL_H

#include "IKernel.h"
#include "tcpnet.h"
#include "cmysql.h"
#include "packdef.h"

#include <cstdio>
#include <list>
#include <string>

struct fileinfo {
    FILE* pFile = nullptr;
    long long userId = 0;
    long long fileId = 0;
    long long FileSize = 0;
    long long pos = 0;
};

class Kernel : public IKernel
{
public:
    Kernel();
    ~Kernel() override;

    static Kernel* GetKernel();
    bool open() override;
    void close() override;
    void dealData(int socketWaiter, std::uint16_t type, const PacketBuffer& payload) override;

private:
    void RegisterRq(int socketWaiter, const PacketBuffer& payload);
    void LoginRq(int socketWaiter, const PacketBuffer& payload);
    void GetFileListRq(int socketWaiter, const PacketBuffer& payload);
    void UploadFileInfoRq(int socketWaiter, const PacketBuffer& payload);
    void UploadFileContentRq(int socketWaiter, const PacketBuffer& payload);
    void Select(int socketWaiter, const PacketBuffer& payload);
    void DeleteFile(int socketWaiter, const PacketBuffer& payload);
    void SharedLinkRq(int socketWaiter, const PacketBuffer& payload);
    void GetLinkRq(int socketWaiter, const PacketBuffer& payload);
    void DownloadFile(int socketWaiter, const PacketBuffer& payload);

    static Kernel* m_pKernel;
    INet* m_pNet;
    CMysql* m_pSql;
    std::string m_systemPath;
    std::list<fileinfo*> m_lstFileInfo;
};

#endif // KERNEL_H
