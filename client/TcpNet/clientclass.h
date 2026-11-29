#ifndef CLIENTCLASS_H
#define CLIENTCLASS_H

#include <QObject>
#include <QByteArray>
#include <cstdint>
#include "INet.h"

class QTcpSocket;
class IKernel;

class ClientClass : public QObject, public INet
{
    Q_OBJECT
public:
    explicit ClientClass(IKernel* pKernel, QObject* parent = nullptr);
    ~ClientClass() override;

    bool ConnectServer(const char* szip = "127.0.0.1", short nport = 8899) override;
    void disConnectServer() override;
    bool SendPacket(std::uint16_t type, const PacketBuffer& payload) override;

private slots:
    void OnReadyRead();
    void OnDisconnected();

private:
    QTcpSocket* m_socket;
    QByteArray m_receiveBuffer;
    IKernel* m_pKernel;
};

#endif // CLIENTCLASS_H
