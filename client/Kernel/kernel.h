#ifndef KERNEL_H
#define KERNEL_H

#include "IKernel.h"
#include "../TcpNet/clientclass.h"
#include <QObject>

class Kernel : public QObject, public IKernel
{
    Q_OBJECT
public:
    explicit Kernel(QObject* parent = nullptr);
    ~Kernel() override;

    bool Connect(const char* szip = "127.0.0.1", short nport = 8899) override;
    void DisConnect() override;
    bool SendPacket(std::uint16_t type, const PacketBuffer& payload) override;
    void DealData(std::uint16_t type, const QByteArray& payload) override;

signals:
    void LoginRs(QByteArray payload);
    void RegisterRs(QByteArray payload);
    void GetFileListRs(QByteArray payload);
    void UploadFileInfoRs(QByteArray payload);
    void Select(QByteArray payload);
    void SharedLink(QByteArray payload);
    void GetLink(QByteArray payload);
    void DownloadFile(QByteArray payload);

private:
    INet* m_pNet;
};

#endif // KERNEL_H
