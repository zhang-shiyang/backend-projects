#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace reactor {

static constexpr uint64_t kBufferDefaultSize = 1024;

class Buffer {
private:
    std::vector<char> _buffer;  // 使用 vector 进行内存空间管理
    uint64_t _reader_idx;       // 读偏移
    uint64_t _writer_idx;       // 写偏移

public:
    Buffer();

    char *Begin();
    char *WritePosition();
    char *ReadPosition();

    uint64_t TailIdleSize() const;
    uint64_t HeadIdleSize() const;
    uint64_t ReadableSize() const;

    void MoveReadOffset(uint64_t len);
    void MoveWriteOffset(uint64_t len);
    void EnsureWriteSpace(uint64_t len);

    // 写入数据
    void Write(const void *data, uint64_t len);
    void WriteAndPush(const void *data, uint64_t len);
    void WriteString(const std::string &data);
    void WriteStringAndPush(const std::string &data);
    void WriteBuffer(Buffer &data);
    void WriteBufferAndPush(Buffer &data);

    // 读取数据
    void Read(void *buf, uint64_t len);
    void ReadAndPop(void *buf, uint64_t len);
    std::string ReadAsString(uint64_t len);
    std::string ReadAsStringAndPop(uint64_t len);

    char *FindLF();
    std::string GetLine();
    std::string GetLineAndPop();

    void Clear();
};

}  // namespace reactor
