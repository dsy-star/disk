#include "../packdef.h"

#include <cassert>
#include <cstring>

int main()
{
    PacketBuffer headerBytes;
    assert(NetProtocol::EncodeFrameHeader(_default_protocol_login_rq,7,headerBytes));
    assert(headerBytes.size() == NetProtocol::HEADER_SIZE);
    assert(headerBytes[0] == 'N' && headerBytes[1] == 'D' && headerBytes[2] == 'S' && headerBytes[3] == 'K');

    NetProtocol::FrameHeader header;
    assert(NetProtocol::DecodeFrameHeader(headerBytes.data(),headerBytes.size(),header));
    assert(header.type == _default_protocol_login_rq);
    assert(header.payloadSize == 7);

    STRU_REGISTER_RQ registerRequest;
    std::strcpy(registerRequest.szName,"alice");
    std::strcpy(registerRequest.szPassword,"secret");
    registerRequest.szTel = 13800138000LL;
    PacketBuffer payload;
    assert(NetProtocol::EncodePayload(registerRequest,payload));
    STRU_REGISTER_RQ decodedRegister;
    assert(NetProtocol::DecodePayload(payload,decodedRegister));
    assert(std::strcmp(decodedRegister.szName,"alice") == 0);
    assert(std::strcmp(decodedRegister.szPassword,"secret") == 0);
    assert(decodedRegister.szTel == registerRequest.szTel);

    STRU_UPLOADFILECONTENT_RQ uploadChunk;
    uploadChunk.UserId = 11;
    uploadChunk.FileId = 22;
    uploadChunk.m_FileNum = 4;
    std::memcpy(uploadChunk.m_FIleContent,"data",4);
    assert(NetProtocol::EncodePayload(uploadChunk,payload));
    STRU_UPLOADFILECONTENT_RQ decodedChunk;
    assert(NetProtocol::DecodePayload(payload,decodedChunk));
    assert(decodedChunk.UserId == 11 && decodedChunk.FileId == 22);
    assert(decodedChunk.m_FileNum == 4);
    assert(std::memcmp(decodedChunk.m_FIleContent,"data",4) == 0);

    STRU_GETFILELIST_RS fileList;
    fileList.szFileNum = 1;
    fileList.isLast = 1;
    std::strcpy(fileList.arrFileInfo[0].szFileName,"report.txt");
    std::strcpy(fileList.arrFileInfo[0].szFileUploadTime,"2026-09-19 12:00:00");
    fileList.arrFileInfo[0].szFileSize = 12345;
    assert(NetProtocol::EncodePayload(fileList,payload));
    STRU_GETFILELIST_RS decodedList;
    assert(NetProtocol::DecodePayload(payload,decodedList));
    assert(decodedList.isLast == 1 && decodedList.szFileNum == 1);
    assert(std::strcmp(decodedList.arrFileInfo[0].szFileName,"report.txt") == 0);
    assert(decodedList.arrFileInfo[0].szFileSize == 12345);

    STRU_DOWNLOADFILE_RS endFrame;
    endFrame.isLast = 1;
    assert(NetProtocol::EncodePayload(endFrame,payload));
    STRU_DOWNLOADFILE_RS decodedEndFrame;
    assert(NetProtocol::DecodePayload(payload,decodedEndFrame));
    assert(decodedEndFrame.isLast == 1 && decodedEndFrame.m_fileNum == 0);

    return 0;
}
