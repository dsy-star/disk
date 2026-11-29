#include "kernel.h"

Kernel::Kernel(QObject* parent)
    : QObject(parent),
      m_pNet(new ClientClass(this))
{
}

Kernel::~Kernel()
{
    DisConnect();
    delete m_pNet;
    m_pNet = nullptr;
}

bool Kernel::Connect(const char* szip, short nport)
{
    return m_pNet && m_pNet->ConnectServer(szip, nport);
}

void Kernel::DisConnect()
{
    if (m_pNet) m_pNet->disConnectServer();
}

bool Kernel::SendPacket(std::uint16_t type, const PacketBuffer& payload)
{
    return m_pNet && m_pNet->SendPacket(type, payload);
}

void Kernel::DealData(std::uint16_t type, const QByteArray& payload)
{
    switch (type) {
    case _default_protocol_login_rs: emit LoginRs(payload); break;
    case _default_protocol_register_rs: emit RegisterRs(payload); break;
    case _default_protocol_getfilelist_rs: emit GetFileListRs(payload); break;
    case _default_protocol_uploadfileinfo_rs: emit UploadFileInfoRs(payload); break;
    case _default_protocol_select_rs: emit Select(payload); break;
    case _default_protocol_sharelink_rs: emit SharedLink(payload); break;
    case _default_protocol_getlink_rs: emit GetLink(payload); break;
    case _default_protocol_downloadfilecontent_rs: emit DownloadFile(payload); break;
    default: break;
    }
}
