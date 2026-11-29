#ifndef PACKDEF_H
#define PACKDEF_H

#include <cstddef>
#include <cstdint>
#include <vector>

constexpr std::uint16_t _default_protocol_register_rq = 1;
constexpr std::uint16_t _default_protocol_register_rs = 2;
constexpr std::uint16_t _default_protocol_login_rq = 3;
constexpr std::uint16_t _default_protocol_login_rs = 4;
constexpr std::uint16_t _default_protocol_getfilelist_rq = 5;
constexpr std::uint16_t _default_protocol_getfilelist_rs = 6;
constexpr std::uint16_t _default_protocol_uploadfileinfo_rq = 7;
constexpr std::uint16_t _default_protocol_uploadfileinfo_rs = 8;
constexpr std::uint16_t _default_protocol_uploadfilecontent_rq = 9;
constexpr std::uint16_t _default_protocol_uploadfilecontent_rs = 10;
constexpr std::uint16_t _default_protocol_deleteflie_rq = 11;
constexpr std::uint16_t _default_protocol_deleteflie_rs = 12;
constexpr std::uint16_t _default_protocol_downloadfileinfo_rq = 13;
constexpr std::uint16_t _default_protocol_downloadfileinfo_rs = 14;
constexpr std::uint16_t _default_protocol_downloadfilecontent_rq = 15;
constexpr std::uint16_t _default_protocol_downloadfilecontent_rs = 16;
constexpr std::uint16_t _default_protocol_select_rq = 17;
constexpr std::uint16_t _default_protocol_select_rs = 18;
constexpr std::uint16_t _default_protocol_sharelink_rq = 19;
constexpr std::uint16_t _default_protocol_sharelink_rs = 20;
constexpr std::uint16_t _default_protocol_getlink_rq = 21;
constexpr std::uint16_t _default_protocol_getlink_rs = 22;

constexpr std::uint8_t _register_res_failed = 0;
constexpr std::uint8_t _register_res_success = 1;
constexpr std::uint8_t _login_res_failde = 0;
constexpr std::uint8_t _login_res_noexist = 1;
constexpr std::uint8_t _login_res_success = 2;
constexpr std::uint8_t _uploadfileinfo_repeat = 0;
constexpr std::uint8_t _uploadfileinfo_contuine = 1;
constexpr std::uint8_t _uploadfileinfo_flashtrans = 2;
constexpr std::uint8_t _uploadfileinfo_normal = 3;
constexpr std::uint8_t _getlink_failed = 0;
constexpr std::uint8_t _getlink_success = 1;

constexpr std::size_t MAX_SIZE = 45;
constexpr std::size_t FILE_NUM = 15;
constexpr std::size_t SQLLEN = 300;
constexpr std::size_t FILE_PATH = 260;
constexpr std::size_t ONE_PAGE = 4096;

using PacketBuffer = std::vector<std::uint8_t>;

struct STRU_REGISTER_RQ { char szName[MAX_SIZE]{}; char szPassword[MAX_SIZE]{}; long long szTel{}; };
struct STRU_REGISTER_RS { std::uint8_t szResult{}; };
struct STRU_LOGIN_RQ { char szName[MAX_SIZE]{}; char szPassword[MAX_SIZE]{}; };
struct STRU_LOGIN_RS { std::uint8_t szResult{}; long long szUserId{}; };
struct STRU_GETFILELIST_RQ { long long szUserId{}; };
struct FileInfo { char szFileName[MAX_SIZE]{}; char szFileUploadTime[MAX_SIZE]{}; long long szFileSize{}; };
struct STRU_GETFILELIST_RS { FileInfo arrFileInfo[FILE_NUM]{}; std::uint32_t szFileNum{}; std::uint8_t isLast{1}; };
struct STRU_UPLOADFILEINFO_RQ {
    long long UserId{}; char szFileName[MAX_SIZE]{}; char szFileUploadTime[MAX_SIZE]{};
    long long szfileSize{}; char szFileMD5[MAX_SIZE]{};
};
struct STRU_UPLOADFILEINFO_RS {
    char szFileMD5[MAX_SIZE]{}; long long fileId{}; long long m_Pos{}; std::uint8_t m_Result{};
};
struct STRU_UPLOADFILECONTENT_RQ {
    long long UserId{}; long long FileId{}; char m_FIleContent[ONE_PAGE]{}; std::uint32_t m_FileNum{};
};
struct STRU_SELECTFILE_RQ { long long UserId{}; char m_KeyWord[MAX_SIZE]{}; };
struct STRU_SELECTFILE_RS { FileInfo arrFileInfo[FILE_NUM]{}; std::uint32_t szFileNum{}; std::uint8_t isLast{1}; };
struct STRU_DELETEFILE_RQ { long long userid{}; char szFileName[MAX_SIZE]{}; };
struct STRU_SHARELINK_RQ { long long userid{}; char szFileName[MAX_SIZE]{}; };
struct STRU_SHARELINK_RS { char szCode[MAX_SIZE]{}; char szFileName[MAX_SIZE]{}; };
struct STRU_GETLINK_RQ { long long userId{}; char szFileUploadTime[MAX_SIZE]{}; char szCode[MAX_SIZE]{}; };
struct STRU_GETLINK_RS {
    char szFileUploadTime[MAX_SIZE]{}; char szFileName[MAX_SIZE]{}; long long szFileSize{}; std::uint8_t szResult{};
};
struct STRU_DOWNLOADFILE_RQ { long long userId{}; char szFileName[MAX_SIZE]{}; };
struct STRU_DOWNLOADFILE_RS { char m_FileContent[ONE_PAGE]{}; std::uint32_t m_fileNum{}; std::uint8_t isLast{}; };

namespace NetProtocol {

constexpr std::uint32_t MAGIC = 0x4e44534bU;
constexpr std::uint16_t VERSION = 1;
constexpr std::size_t HEADER_SIZE = 12;
constexpr std::uint32_t MAX_PAYLOAD_SIZE = 8U * 1024U * 1024U;

struct FrameHeader { std::uint16_t type{}; std::uint32_t payloadSize{}; };

bool EncodeFrameHeader(std::uint16_t type, std::uint32_t payloadSize, PacketBuffer& output);
bool DecodeFrameHeader(const std::uint8_t* data, std::size_t size, FrameHeader& output);

#define DECLARE_CODEC(Type) \
    bool EncodePayload(const Type& value, PacketBuffer& output); \
    bool DecodePayload(const PacketBuffer& input, Type& value)

DECLARE_CODEC(STRU_REGISTER_RQ);
DECLARE_CODEC(STRU_REGISTER_RS);
DECLARE_CODEC(STRU_LOGIN_RQ);
DECLARE_CODEC(STRU_LOGIN_RS);
DECLARE_CODEC(STRU_GETFILELIST_RQ);
DECLARE_CODEC(STRU_GETFILELIST_RS);
DECLARE_CODEC(STRU_UPLOADFILEINFO_RQ);
DECLARE_CODEC(STRU_UPLOADFILEINFO_RS);
DECLARE_CODEC(STRU_UPLOADFILECONTENT_RQ);
DECLARE_CODEC(STRU_SELECTFILE_RQ);
DECLARE_CODEC(STRU_SELECTFILE_RS);
DECLARE_CODEC(STRU_DELETEFILE_RQ);
DECLARE_CODEC(STRU_SHARELINK_RQ);
DECLARE_CODEC(STRU_SHARELINK_RS);
DECLARE_CODEC(STRU_GETLINK_RQ);
DECLARE_CODEC(STRU_GETLINK_RS);
DECLARE_CODEC(STRU_DOWNLOADFILE_RQ);
DECLARE_CODEC(STRU_DOWNLOADFILE_RS);

#undef DECLARE_CODEC

} // namespace NetProtocol

#endif // PACKDEF_H
