#include "clientclass.h"

#include "../Kernel/IKernel.h"
#include <QTcpSocket>

ClientClass::ClientClass(IKernel* pKernel, QObject* parent)
    : QObject(parent),
      m_socket(new QTcpSocket(this)),
      m_pKernel(pKernel)
{
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientClass::OnReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientClass::OnDisconnected);
}

ClientClass::~ClientClass()
{
    disConnectServer();
}

bool ClientClass::ConnectServer(const char* szip, short nport)
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) return true;
    m_socket->connectToHost(QString::fromLocal8Bit(szip), static_cast<quint16>(nport));
    return m_socket->waitForConnected(5000);
}

void ClientClass::disConnectServer()
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
        if (m_socket->state() != QAbstractSocket::UnconnectedState)
            m_socket->abort();
    }
    m_receiveBuffer.clear();
}

bool ClientClass::SendPacket(std::uint16_t type, const PacketBuffer& payload)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState ||
        payload.size() > NetProtocol::MAX_PAYLOAD_SIZE) return false;

    PacketBuffer header;
    if (!NetProtocol::EncodeFrameHeader(type, static_cast<std::uint32_t>(payload.size()), header))
        return false;

    QByteArray frame(reinterpret_cast<const char*>(header.data()), static_cast<int>(header.size()));
    if (!payload.empty())
        frame.append(reinterpret_cast<const char*>(payload.data()), static_cast<int>(payload.size()));
    return m_socket->write(frame) == frame.size();
}

void ClientClass::OnReadyRead()
{
    m_receiveBuffer.append(m_socket->readAll());
    while (m_receiveBuffer.size() >= static_cast<int>(NetProtocol::HEADER_SIZE)) {
        NetProtocol::FrameHeader header;
        const auto* headerData = reinterpret_cast<const std::uint8_t*>(m_receiveBuffer.constData());
        if (!NetProtocol::DecodeFrameHeader(headerData, NetProtocol::HEADER_SIZE, header)) {
            m_socket->abort();
            m_receiveBuffer.clear();
            return;
        }

        const qint64 frameSize = static_cast<qint64>(NetProtocol::HEADER_SIZE) + header.payloadSize;
        if (m_receiveBuffer.size() < frameSize) return;
        const QByteArray payload = m_receiveBuffer.mid(static_cast<int>(NetProtocol::HEADER_SIZE),
                                                       static_cast<int>(header.payloadSize));
        m_receiveBuffer.remove(0, static_cast<int>(frameSize));
        if (m_pKernel) m_pKernel->DealData(header.type, payload);
    }
}

void ClientClass::OnDisconnected()
{
    m_receiveBuffer.clear();
}
