#ifndef INET_H
#define INET_H

#include "../packdef.h"

class INet {
public:
    virtual ~INet() = default;
    virtual bool ConnectServer(const char* szip = "127.0.0.1", short nport = 8899) = 0;
    virtual void disConnectServer() = 0;
    virtual bool SendPacket(std::uint16_t type, const PacketBuffer& payload) = 0;
};

#endif // INET_H
