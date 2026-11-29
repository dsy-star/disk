#ifndef IKERNEL_H
#define IKERNEL_H

#include <QByteArray>
#include <cstdint>
#include "../packdef.h"

class IKernel {
public:
    virtual ~IKernel() = default;
    virtual bool Connect(const char* szip = "127.0.0.1", short nport = 8899) = 0;
    virtual void DisConnect() = 0;
    virtual bool SendPacket(std::uint16_t type, const PacketBuffer& payload) = 0;
    virtual void DealData(std::uint16_t type, const QByteArray& payload) = 0;
};

#endif // IKERNEL_H
