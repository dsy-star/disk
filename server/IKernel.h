#ifndef IKERNEL_H
#define IKERNEL_H
#include <cstdint>
#include <vector>

class IKernel{
public:
    IKernel(){}
    virtual ~IKernel(){}
public:
    virtual bool open() = 0;
    virtual void close() = 0;
    virtual void dealData(int scoketWaiter,std::uint16_t type,const std::vector<std::uint8_t>& payload) = 0;//用来处理接收到的数据

};

#endif // IKERNEL_H
