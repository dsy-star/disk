#ifndef INET_H
#define INET_H
#include <cstdint>
#include <vector>

class INet{
public:
    INet(){}
    virtual ~INet(){}
public:
    virtual bool InitNetWork(std::uint32_t dwip = 0,std::uint16_t nport = 8899) = 0;//默认参数 服务器ip和端口号
    virtual void UnitNetWork() = 0;
    virtual bool SendData(int sockwaitor,std::uint16_t type,const std::vector<std::uint8_t>& payload) = 0;
};

#endif // INET_H
