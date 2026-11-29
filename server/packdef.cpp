#include "packdef.h"

#include <cstring>
#include <limits>

namespace {

class Writer {
public:
    explicit Writer(PacketBuffer& output) : output_(output) { output_.clear(); }

    void U8(std::uint8_t value) { output_.push_back(value); }
    void U16(std::uint16_t value) {
        output_.push_back(static_cast<std::uint8_t>(value >> 8));
        output_.push_back(static_cast<std::uint8_t>(value));
    }
    void U32(std::uint32_t value) {
        output_.push_back(static_cast<std::uint8_t>(value >> 24));
        output_.push_back(static_cast<std::uint8_t>(value >> 16));
        output_.push_back(static_cast<std::uint8_t>(value >> 8));
        output_.push_back(static_cast<std::uint8_t>(value));
    }
    void I64(long long value) {
        const std::uint64_t data = static_cast<std::uint64_t>(value);
        for(int shift = 56; shift >= 0; shift -= 8) {
            output_.push_back(static_cast<std::uint8_t>(data >> shift));
        }
    }
    bool String(const char* value, std::size_t capacity) {
        std::size_t length = 0;
        while(length < capacity && value[length] != '\0') ++length;
        if(length >= capacity || length > std::numeric_limits<std::uint16_t>::max()) return false;
        U16(static_cast<std::uint16_t>(length));
        output_.insert(output_.end(), value, value + length);
        return true;
    }
    bool Bytes(const char* value, std::size_t length) {
        if(length > std::numeric_limits<std::uint32_t>::max()) return false;
        U32(static_cast<std::uint32_t>(length));
        output_.insert(output_.end(), value, value + length);
        return true;
    }

private:
    PacketBuffer& output_;
};

class Reader {
public:
    explicit Reader(const PacketBuffer& input) : Reader(input.data(), input.size()) {}
    Reader(const std::uint8_t* data, std::size_t size) : data_(data), size_(size), offset_(0) {}

    bool U8(std::uint8_t& value) {
        if(!Available(1)) return false;
        value = data_[offset_++];
        return true;
    }
    bool U16(std::uint16_t& value) {
        if(!Available(2)) return false;
        value = (static_cast<std::uint16_t>(data_[offset_]) << 8) |
                static_cast<std::uint16_t>(data_[offset_ + 1]);
        offset_ += 2;
        return true;
    }
    bool U32(std::uint32_t& value) {
        if(!Available(4)) return false;
        value = (static_cast<std::uint32_t>(data_[offset_]) << 24) |
                (static_cast<std::uint32_t>(data_[offset_ + 1]) << 16) |
                (static_cast<std::uint32_t>(data_[offset_ + 2]) << 8) |
                static_cast<std::uint32_t>(data_[offset_ + 3]);
        offset_ += 4;
        return true;
    }
    bool I64(long long& value) {
        if(!Available(8)) return false;
        std::uint64_t data = 0;
        for(int index = 0; index < 8; ++index) data = (data << 8) | data_[offset_ + index];
        offset_ += 8;
        value = static_cast<long long>(data);
        return true;
    }
    bool String(char* value, std::size_t capacity) {
        std::uint16_t length = 0;
        if(!U16(length) || length >= capacity || !Available(length)) return false;
        std::memcpy(value, data_ + offset_, length);
        value[length] = '\0';
        offset_ += length;
        return true;
    }
    bool Bytes(char* value, std::size_t capacity, std::uint32_t& length) {
        if(!U32(length) || length > capacity || !Available(length)) return false;
        std::memcpy(value, data_ + offset_, length);
        offset_ += length;
        return true;
    }
    bool Finished() const { return offset_ == size_; }

private:
    bool Available(std::size_t length) const { return offset_ <= size_ && length <= size_ - offset_; }
    const std::uint8_t* data_;
    std::size_t size_;
    std::size_t offset_;
};

bool EncodeFileInfo(Writer& writer, const FileInfo& value) {
    if(!writer.String(value.szFileName, MAX_SIZE) || !writer.String(value.szFileUploadTime, MAX_SIZE)) return false;
    writer.I64(value.szFileSize);
    return true;
}

bool DecodeFileInfo(Reader& reader, FileInfo& value) {
    return reader.String(value.szFileName, MAX_SIZE) &&
           reader.String(value.szFileUploadTime, MAX_SIZE) && reader.I64(value.szFileSize);
}

} // namespace

namespace NetProtocol {

bool EncodeFrameHeader(std::uint16_t type, std::uint32_t payloadSize, PacketBuffer& output) {
    if(type == 0 || payloadSize > MAX_PAYLOAD_SIZE) return false;
    Writer writer(output);
    writer.U32(MAGIC);
    writer.U16(VERSION);
    writer.U16(type);
    writer.U32(payloadSize);
    return output.size() == HEADER_SIZE;
}

bool DecodeFrameHeader(const std::uint8_t* data, std::size_t size, FrameHeader& output) {
    Reader reader(data, size);
    std::uint32_t magic = 0;
    std::uint16_t version = 0;
    return reader.U32(magic) && reader.U16(version) && reader.U16(output.type) &&
           reader.U32(output.payloadSize) && reader.Finished() && magic == MAGIC &&
           version == VERSION && output.type != 0 && output.payloadSize <= MAX_PAYLOAD_SIZE;
}

bool EncodePayload(const STRU_REGISTER_RQ& v, PacketBuffer& out) { Writer w(out); if(!w.String(v.szName, MAX_SIZE) || !w.String(v.szPassword, MAX_SIZE)) return false; w.I64(v.szTel); return true; }
bool DecodePayload(const PacketBuffer& in, STRU_REGISTER_RQ& v) { Reader r(in); return r.String(v.szName, MAX_SIZE) && r.String(v.szPassword, MAX_SIZE) && r.I64(v.szTel) && r.Finished(); }
bool EncodePayload(const STRU_REGISTER_RS& v, PacketBuffer& out) { Writer w(out); w.U8(v.szResult); return true; }
bool DecodePayload(const PacketBuffer& in, STRU_REGISTER_RS& v) { Reader r(in); return r.U8(v.szResult) && r.Finished(); }
bool EncodePayload(const STRU_LOGIN_RQ& v, PacketBuffer& out) { Writer w(out); return w.String(v.szName, MAX_SIZE) && w.String(v.szPassword, MAX_SIZE); }
bool DecodePayload(const PacketBuffer& in, STRU_LOGIN_RQ& v) { Reader r(in); return r.String(v.szName, MAX_SIZE) && r.String(v.szPassword, MAX_SIZE) && r.Finished(); }
bool EncodePayload(const STRU_LOGIN_RS& v, PacketBuffer& out) { Writer w(out); w.U8(v.szResult); w.I64(v.szUserId); return true; }
bool DecodePayload(const PacketBuffer& in, STRU_LOGIN_RS& v) { Reader r(in); return r.U8(v.szResult) && r.I64(v.szUserId) && r.Finished(); }
bool EncodePayload(const STRU_GETFILELIST_RQ& v, PacketBuffer& out) { Writer w(out); w.I64(v.szUserId); return true; }
bool DecodePayload(const PacketBuffer& in, STRU_GETFILELIST_RQ& v) { Reader r(in); return r.I64(v.szUserId) && r.Finished(); }

bool EncodePayload(const STRU_GETFILELIST_RS& v, PacketBuffer& out) {
    if(v.szFileNum > FILE_NUM) return false;
    Writer w(out); w.U8(v.isLast); w.U32(v.szFileNum);
    for(std::uint32_t i = 0; i < v.szFileNum; ++i) if(!EncodeFileInfo(w, v.arrFileInfo[i])) return false;
    return true;
}
bool DecodePayload(const PacketBuffer& in, STRU_GETFILELIST_RS& v) {
    Reader r(in); if(!r.U8(v.isLast) || !r.U32(v.szFileNum) || v.szFileNum > FILE_NUM) return false;
    for(std::uint32_t i = 0; i < v.szFileNum; ++i) if(!DecodeFileInfo(r, v.arrFileInfo[i])) return false;
    return r.Finished();
}

bool EncodePayload(const STRU_UPLOADFILEINFO_RQ& v, PacketBuffer& out) {
    Writer w(out); w.I64(v.UserId);
    if(!w.String(v.szFileName, MAX_SIZE) || !w.String(v.szFileUploadTime, MAX_SIZE)) return false;
    w.I64(v.szfileSize); return w.String(v.szFileMD5, MAX_SIZE);
}
bool DecodePayload(const PacketBuffer& in, STRU_UPLOADFILEINFO_RQ& v) {
    Reader r(in); return r.I64(v.UserId) && r.String(v.szFileName, MAX_SIZE) &&
        r.String(v.szFileUploadTime, MAX_SIZE) && r.I64(v.szfileSize) &&
        r.String(v.szFileMD5, MAX_SIZE) && r.Finished();
}
bool EncodePayload(const STRU_UPLOADFILEINFO_RS& v, PacketBuffer& out) {
    Writer w(out); if(!w.String(v.szFileMD5, MAX_SIZE)) return false;
    w.I64(v.fileId); w.I64(v.m_Pos); w.U8(v.m_Result); return true;
}
bool DecodePayload(const PacketBuffer& in, STRU_UPLOADFILEINFO_RS& v) {
    Reader r(in); return r.String(v.szFileMD5, MAX_SIZE) && r.I64(v.fileId) &&
        r.I64(v.m_Pos) && r.U8(v.m_Result) && r.Finished();
}
bool EncodePayload(const STRU_UPLOADFILECONTENT_RQ& v, PacketBuffer& out) {
    if(v.m_FileNum > ONE_PAGE) return false;
    Writer w(out); w.I64(v.UserId); w.I64(v.FileId); return w.Bytes(v.m_FIleContent, v.m_FileNum);
}
bool DecodePayload(const PacketBuffer& in, STRU_UPLOADFILECONTENT_RQ& v) {
    Reader r(in); return r.I64(v.UserId) && r.I64(v.FileId) &&
        r.Bytes(v.m_FIleContent, ONE_PAGE, v.m_FileNum) && r.Finished();
}
bool EncodePayload(const STRU_SELECTFILE_RQ& v, PacketBuffer& out) { Writer w(out); w.I64(v.UserId); return w.String(v.m_KeyWord, MAX_SIZE); }
bool DecodePayload(const PacketBuffer& in, STRU_SELECTFILE_RQ& v) { Reader r(in); return r.I64(v.UserId) && r.String(v.m_KeyWord, MAX_SIZE) && r.Finished(); }

bool EncodePayload(const STRU_SELECTFILE_RS& v, PacketBuffer& out) {
    if(v.szFileNum > FILE_NUM) return false;
    Writer w(out); w.U8(v.isLast); w.U32(v.szFileNum);
    for(std::uint32_t i = 0; i < v.szFileNum; ++i) if(!EncodeFileInfo(w, v.arrFileInfo[i])) return false;
    return true;
}
bool DecodePayload(const PacketBuffer& in, STRU_SELECTFILE_RS& v) {
    Reader r(in); if(!r.U8(v.isLast) || !r.U32(v.szFileNum) || v.szFileNum > FILE_NUM) return false;
    for(std::uint32_t i = 0; i < v.szFileNum; ++i) if(!DecodeFileInfo(r, v.arrFileInfo[i])) return false;
    return r.Finished();
}

bool EncodePayload(const STRU_DELETEFILE_RQ& v, PacketBuffer& out) { Writer w(out); w.I64(v.userid); return w.String(v.szFileName, MAX_SIZE); }
bool DecodePayload(const PacketBuffer& in, STRU_DELETEFILE_RQ& v) { Reader r(in); return r.I64(v.userid) && r.String(v.szFileName, MAX_SIZE) && r.Finished(); }
bool EncodePayload(const STRU_SHARELINK_RQ& v, PacketBuffer& out) { Writer w(out); w.I64(v.userid); return w.String(v.szFileName, MAX_SIZE); }
bool DecodePayload(const PacketBuffer& in, STRU_SHARELINK_RQ& v) { Reader r(in); return r.I64(v.userid) && r.String(v.szFileName, MAX_SIZE) && r.Finished(); }
bool EncodePayload(const STRU_SHARELINK_RS& v, PacketBuffer& out) { Writer w(out); return w.String(v.szCode, MAX_SIZE) && w.String(v.szFileName, MAX_SIZE); }
bool DecodePayload(const PacketBuffer& in, STRU_SHARELINK_RS& v) { Reader r(in); return r.String(v.szCode, MAX_SIZE) && r.String(v.szFileName, MAX_SIZE) && r.Finished(); }
bool EncodePayload(const STRU_GETLINK_RQ& v, PacketBuffer& out) { Writer w(out); w.I64(v.userId); return w.String(v.szFileUploadTime, MAX_SIZE) && w.String(v.szCode, MAX_SIZE); }
bool DecodePayload(const PacketBuffer& in, STRU_GETLINK_RQ& v) { Reader r(in); return r.I64(v.userId) && r.String(v.szFileUploadTime, MAX_SIZE) && r.String(v.szCode, MAX_SIZE) && r.Finished(); }
bool EncodePayload(const STRU_GETLINK_RS& v, PacketBuffer& out) {
    Writer w(out); if(!w.String(v.szFileUploadTime, MAX_SIZE) || !w.String(v.szFileName, MAX_SIZE)) return false;
    w.I64(v.szFileSize); w.U8(v.szResult); return true;
}
bool DecodePayload(const PacketBuffer& in, STRU_GETLINK_RS& v) {
    Reader r(in); return r.String(v.szFileUploadTime, MAX_SIZE) && r.String(v.szFileName, MAX_SIZE) &&
        r.I64(v.szFileSize) && r.U8(v.szResult) && r.Finished();
}
bool EncodePayload(const STRU_DOWNLOADFILE_RQ& v, PacketBuffer& out) { Writer w(out); w.I64(v.userId); return w.String(v.szFileName, MAX_SIZE); }
bool DecodePayload(const PacketBuffer& in, STRU_DOWNLOADFILE_RQ& v) { Reader r(in); return r.I64(v.userId) && r.String(v.szFileName, MAX_SIZE) && r.Finished(); }
bool EncodePayload(const STRU_DOWNLOADFILE_RS& v, PacketBuffer& out) {
    if(v.m_fileNum > ONE_PAGE) return false;
    Writer w(out); w.U8(v.isLast); return w.Bytes(v.m_FileContent, v.m_fileNum);
}
bool DecodePayload(const PacketBuffer& in, STRU_DOWNLOADFILE_RS& v) {
    Reader r(in); return r.U8(v.isLast) && r.Bytes(v.m_FileContent, ONE_PAGE, v.m_fileNum) && r.Finished();
}

} // namespace NetProtocol
